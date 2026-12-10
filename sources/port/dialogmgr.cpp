/* dialogmgr.cpp -- the port's Dialog, Control and List Manager (win 0x004cea90..0x004d2950) */

#include "game.h"
#include "render.h"
#include "sound.h"
#include "dialogs.h"
#include "painter.h"
#include "canvas.h"
#include "uiscale.h"
#include "platform.h"
#include "screen.h"
#include "player.h"
#include "dialoglayout.h"
#include "dialogitems.h"
#include "crashlog.h"
#include "text.h"
#include <algorithm>

/* the dialog manager's globals */
DialogPtr gCurDialog;
static std::vector<DialogPtr> gDialogStack;      /* open dialogs, the frontmost last */
int32_t gBlinkTick;
uint32_t gClickTime;
void *gClickDialog;
void *gClickItem;

int32_t gCaretPhase = 1;                             /* 0x00576130 (name invented) */

// FUNCTION: EVNOVA 0x004cea90
void *nv_GetDialogItemRecord(DialogPtr dlg, int32_t item)
{
    return dlg->items->At(item);
}

/* makes the layout's items in order; the first focusable one becomes the dialog's editItem */
static void AddLayoutItems(DialogPtr dlg, const DialogLayout &layout)
{
    for (const LayoutItem &entry : layout.items) {
        ControlRecord *item = MakeItem(dlg, entry);
        if (item != nullptr && dlg->editItem == 0 && item->Focusable())
            dlg->editItem = item->itemNo;
    }
}

/* moves the dialog a pixel at most from where it was put, so it shows one to one on the screen; the last shift is
   undone first, so repeated moves do not drift */
static void FitDialogToScreen(DialogPtr dlg)
{
    OffsetRect(&dlg->bounds, -dlg->fit.h, -dlg->fit.v);
    dlg->fit.h = UI::FitStartX(dlg->bounds.left, dlg->bounds.right - dlg->bounds.left) - dlg->bounds.left;
    dlg->fit.v = UI::FitStartY(dlg->bounds.top, dlg->bounds.bottom - dlg->bounds.top) - dlg->bounds.top;
    OffsetRect(&dlg->bounds, dlg->fit.h, dlg->fit.v);
}

/* sets a new dialog's size, centred on the screen and fitted; its fit must still be 0 */
static void SetDialogBounds(DialogPtr dlg, short width, short height)
{
    dlg->bounds.top = ((int32_t)UI::ScreenHeight() - height) / 2;
    dlg->bounds.left = ((int32_t)UI::ScreenWidth() - width) / 2;
    dlg->bounds.bottom = dlg->bounds.top + height;
    dlg->bounds.right = dlg->bounds.left + width;
    FitDialogToScreen(dlg);
}

/* a dialog built from a layout and made current */
DialogPtr NewDialogFromLayout(const DialogLayout &layout, DialogUpdateProc updateProc, DialogEventProc eventProc)
{
    DialogPtr dlg;

    dlg = (DialogPtr)AllocAPointer(sizeof(DialogRecord));
    dlg->itemCount = 0;
    dlg->editItem = 0;
    dlg->defaultItem = 0;
    dlg->updateProc = (void *)updateProc;
    dlg->eventProc = (void *)eventProc;
    dlg->needsUpdate = 1;
    dlg->visible = 1;
    SetDialogBounds(dlg, layout.width, layout.height);
    dlg->items = new DialogItems(layout.colours);
    AddLayoutItems(dlg, layout);
    dlg->portRect.top = dlg->bounds.top;
    dlg->portRect.left = dlg->bounds.left;
    dlg->portRect.bottom = dlg->bounds.bottom;
    dlg->portRect.right = dlg->bounds.right;
    OffsetRect(&dlg->portRect, -dlg->bounds.left, -dlg->bounds.top);
    CreateTargetContainer((TargetContainer *)dlg, dlg->portRect);
    UI::Painter(UI::Surface::Dialog(dlg)).Fill(dlg->portRect, dlg->items->colours.paper);
    gDialogStack.push_back(dlg);
    gCurDialog = dlg;
    MouseClicked = 0;
    MouseFlushWheel();
    return dlg;
}

/* builds a dialog from its DLOG and DITL and makes it current; NULL when either is missing or the DLOG is too short */
// FUNCTION: EVNOVA 0x004cf760
DialogPtr GetNewDialog(short dlogID, DialogUpdateProc updateProc, DialogEventProc eventProc)
{
    DialogPtr dlg;
    Handle dlogRes;
    Handle ditlRes;
    short ditlID;
    DialogLayout layout;

    dlogRes = GetResource(kDLOGType, dlogID);
    if (dlogRes == NULL)
        return NULL;
    LockAHandle(dlogRes);
    if (!ReadDlog((const unsigned char *)*dlogRes, GetAHandleSize(dlogRes), layout, ditlID)) {
        ReleaseResource(dlogRes);
        return NULL;
    }
    ditlRes = GetResource(kDITLType, ditlID);
    if (ditlRes == NULL) {
        ReleaseResource(dlogRes);
        return NULL;
    }
    LockAHandle(ditlRes);
    ReadDitl((const unsigned char *)*ditlRes, GetAHandleSize(ditlRes), layout);
    dlg = NewDialogFromLayout(layout, updateProc, eventProc);
    ReleaseResource(ditlRes);
    ReleaseResource(dlogRes);
    return dlg;
}

/* a dialog of width x height built from an item list (item 1 first) instead of DLOG/DITL resources */
DialogPtr NewDialogFromItems(short width, short height, const DialogItemSpec *items, short count,
                             DialogUpdateProc updateProc, DialogEventProc eventProc)
{
    DialogLayout layout;

    layout.width = width;
    layout.height = height;
    for (short i = 0; i < count; i++) {
        const DialogItemSpec &spec = items[i];
        LayoutItem entry;
        entry.kind = KindFromByte(spec.kind);
        entry.disabled = (spec.kind & kItemDisabledBit) != 0;
        SetRect(&entry.box, spec.left, spec.top, spec.right, spec.bottom);
        // BUG: a control spec, or an icon/picture spec with the high bit, gets resource 0
        // BUG: a user item's text is dropped
        if (spec.kind == kPictureItem || spec.kind == kIconItem)
            entry.resID = spec.resID;
        else if (IsTextKind(entry.kind))
            entry.text = spec.text != NULL ? spec.text : "";
        layout.items.push_back(entry);
    }
    return NewDialogFromLayout(layout, updateProc, eventProc);
}

static void ArmInputGuard(DialogPtr dlg)
{
    dlg->inputGuarded = 1;
    dlg->inputGuardTimed = 0;
    if (dlg->visible != 0)
        dlg->needsUpdate = 1;
}

/* ModalDialog drops all input for `ms`, then until no key or button is held; again each time it is back on top */
void GuardDialogInput(DialogPtr dlg, short ms)
{
    if (dlg == NULL || ms <= 0)
        return;
    dlg->inputGuardMs = (uint32_t)ms;
    ArmInputGuard(dlg);
}

bool DialogInputGuarded(DialogPtr dlg)
{
    return dlg != NULL && dlg->inputGuarded != 0;
}

static ControlRecord *FocusedEditField(void);

/* frees the dialog and its items and takes it off the stack; the dialog under it becomes current */
// FUNCTION: EVNOVA 0x004cf890
// FUNCTION: EVNOVA 0x0046e8e0
// MAC: _DisposeDialogNoFlash i386 0x00007f91 ppc 0x00009db4
void DisposeDialog(DialogPtr dlg)
{
    auto it = std::find(gDialogStack.begin(), gDialogStack.end(), dlg);
    if (it == gDialogStack.end()) {
        crashlog("DisposeDialog: the dialog is not open");
        return;
    }
    if (dlg != gDialogStack.back())
        crashlog("DisposeDialog: the dialog is not the frontmost");
    gDialogStack.erase(it);
    delete dlg->items;
    dlg->items = NULL;
    DisposeTargetContainer((TargetContainer *)dlg);
    DeallocAPointer(dlg);
    gCurDialog = gDialogStack.empty() ? NULL : gDialogStack.back();
    if (gCurDialog != NULL && gCurDialog->inputGuardMs != 0)
        ArmInputGuard(gCurDialog);
    if (FocusedEditField() == NULL)
        PlatSetTextInput(0, NULL);
    MouseFlushWheel();
    RedrawDialogs();
    ScreenEndScene();
}

/* an absent item: zeros and a NULL handle */
// FUNCTION: EVNOVA 0x004cf960
void GetDialogItem(DialogPtr dlg, int32_t item, short *type, Handle *handle,
                   Rect *box)
{
    ControlRecord *rec;

    rec = (ControlRecord *)nv_GetDialogItemRecord(dlg, item);
    if (type != NULL)
        *type = rec != NULL ? rec->kind : 0;
    if (handle != NULL)
        *handle = (Handle)rec;
    if (box != NULL) {
        box->top = rec != NULL ? rec->box.top : 0;
        box->left = rec != NULL ? rec->box.left : 0;
        box->bottom = rec != NULL ? rec->box.bottom : 0;
        box->right = rec != NULL ? rec->box.right : 0;
    }
}

/* only the box is stored; type and handle are set when the item is built */
// FUNCTION: EVNOVA 0x004cf9f0
void SetDialogItem(DialogPtr dlg, int32_t item, short type, void *handle,
                   const Rect *box)
{
    ControlRecord *rec;

    rec = (ControlRecord *)nv_GetDialogItemRecord(dlg, item);
    if (rec == NULL)
        return;
    if (box != NULL) {
        rec->box.top = box->top;
        rec->box.left = box->left;
        rec->box.bottom = box->bottom;
        rec->box.right = box->right;
        rec->owner->needsUpdate = 1;
    }
}

// FUNCTION: EVNOVA 0x004cfa40
void SetDialogDefaultItem(DialogPtr dlg, int32_t value)
{
    dlg->defaultItem = value;
    dlg->needsUpdate = 1;
}

/* the item as a pop-up; nullptr when ctl is NULL or not a pop-up */
static DialogItem::PopUp *AsPopUp(ControlPtr ctl)
{
    return ctl != nullptr && ctl->kind == kPopUpItem ? static_cast<DialogItem::PopUp *>(ctl) : nullptr;
}

/* number of entries in a pop-up; 0 for any other item, or NULL */
int32_t CountMenuItems(ControlPtr ctl)
{
    DialogItem::PopUp *pop = AsPopUp(ctl);
    return pop != nullptr ? (int32_t)pop->entries.size() : 0;
}

/* entry index (from 1) of a pop-up; "" when the item is not a pop-up or the index is out of range */
// FUNCTION: EVNOVA 0x004cfa60
void GetMenuItemCText(ControlPtr ctl, int index, char *text)
{
    if (index < 1 || index > CountMenuItems(ctl))
        text[0] = 0;
    else
        strcpy(text, AsPopUp(ctl)->entries[index - 1].c_str());
}

/* a Pascal string of up to kStr255Max bytes from a string */
static void ToStr255(const std::string &from, unsigned char *text)
{
    size_t length = std::min(from.size(), kStr255Max);

    text[0] = (unsigned char)length;
    memcpy(text + 1, from.data(), length);
}

/* the entry as a Str255 */
// FUNCTION: EVNOVA 0x004cfac0
void GetMenuItemText(ControlPtr ctl, int index, unsigned char *text)
{
    if (index < 1 || index > CountMenuItems(ctl))
        text[0] = 0;
    else
        ToStr255(AsPopUp(ctl)->entries[index - 1], text);
}

/* an editable item's selection (minValue/maxValue) becomes the whole text; NULL clears it without a redraw */
// FUNCTION: EVNOVA 0x004cfb10
void SetControlText(ControlPtr ctl, const char *text)
{
    if (ctl == NULL)
        return;

    std::string set = text != NULL ? text : "";

    ctl->text = set;
    ctl->hasText = text != NULL;
    if (text != NULL) {
        if (ctl->kind == kEditTextItem) {
            ctl->minValue = 0;
            ctl->maxValue = (int32_t)ctl->text.size();
        }
        ctl->owner->needsUpdate = 1;
    }
}

// FUNCTION: EVNOVA 0x004cfb90
void SetDialogItemText(Handle item, const unsigned char *text)
{
    SetControlText((ControlPtr)item, FromPascal(text).c_str());
}

/* the whole text ("" for none, a picture or an icon) */
// FUNCTION: EVNOVA 0x004cfbe0
void GetControlText(ControlPtr ctl, char *text)
{
    if (ctl != NULL && ctl->ShowsText())
        strcpy(text, ctl->text.c_str());
    else
        *text = 0;
}

/* the text as a Str255 */
// FUNCTION: EVNOVA 0x004cfc10
void GetDialogItemText(Handle item, unsigned char *text)
{
    ControlPtr ctl = (ControlPtr)item;

    if (ctl != NULL && ctl->ShowsText())
        ToStr255(ctl->text, text);
    else
        text[0] = 0;
}

/* the item is not read: the whole dialog is redrawn */
// FUNCTION: EVNOVA 0x004cfc60
void InvalDialogItem(DialogPtr dlg, int32_t item)
{
    dlg->needsUpdate = 1;
}

void SetControlTitle(ControlPtr ctl, const unsigned char *text)
{
    if (ctl == NULL)
        return;
    switch (ctl->kind) {
    case kButtonItem:
    case kCheckBoxItem:
        SetDialogItemText((Handle)ctl, text);
    }
}

/* the range kept to the text; any item becomes the focus */
// FUNCTION: EVNOVA 0x004cfca0
void SelectDialogItemText(DialogPtr dlg, int32_t item, int32_t start, int32_t end)
{
    ControlRecord *rec;
    int32_t len;

    rec = (ControlRecord *)nv_GetDialogItemRecord(dlg, item);
    if (rec != NULL) {
        rec->minValue = start;
        rec->maxValue = end;
        if (rec->ShowsText()) {
            len = (int32_t)rec->text.size();
            if (rec->minValue < 0)
                rec->minValue = 0;
            if (rec->maxValue > len)
                rec->maxValue = len;
            if (rec->minValue > rec->maxValue)
                rec->minValue = rec->maxValue;
        } else {
            rec->minValue = 0;
            rec->maxValue = 0;
        }
        dlg->editItem = rec->itemNo;
        dlg->needsUpdate = 1;
    }
}


// FUNCTION: EVNOVA 0x004cfd30
Rect *GetDialogPortRect(DialogPtr dlg)
{
    return &dlg->portRect;
}

/* clamped to the control's range: a pop-up's to its entries (1 with none), an edit field's to its selection */
void SetControlValue(ControlPtr ctl, int32_t value)
{
    int32_t lo;
    int32_t hi;

    if (ctl != NULL) {
        lo = ctl->minValue;
        hi = ctl->maxValue;
        if (DialogItem::PopUp *pop = AsPopUp(ctl)) {
            lo = 1;
            hi = std::max<int32_t>(1, (int32_t)pop->entries.size());
        }
        if (value < lo)
            value = lo;
        else if (value > hi)
            value = hi;
        ctl->value = value;
        ctl->owner->needsUpdate = 1;
    }
}

// FUNCTION: EVNOVA 0x004cfd80
int32_t GetControlValue(ControlPtr ctl)
{
    int32_t value;

    value = 0;
    if (ctl != NULL)
        value = ctl->value;
    return value;
}

// FUNCTION: EVNOVA 0x004cfdb0
void RedrawDialog(DialogPtr dlg)
{
    dlg->needsUpdate = 1;
}

/* InvalDialogRect (the InvalWindowRect twin). */
// FUNCTION: EVNOVA 0x004cfdc0
void InvalDialogRect(DialogPtr dlg, Rect *box)
{
    dlg->needsUpdate = 1;
}

/* Hand one event to the dialog's filter. */
static Boolean RunFilter(DialogPtr dlg, const DialogEvent &ev, short *itemHit)
{
    return ((DialogEventProc)dlg->eventProc)(dlg, ev, itemHit);
}

/* true while guarded: drops the waiting input; redraws the dialog when the guard ends */
static bool HoldInputGuard(DialogPtr dlg)
{
    KeyPress press;

    if (!DialogInputGuarded(dlg))
        return false;
    if (!dlg->inputGuardTimed) {
        dlg->inputGuardTimed = 1;
        dlg->inputGuardStart = (uint32_t)TimerGetTicks();
    }
    while (KeyboardTake(&press))
        ;
    MouseClicked = 0;
    MouseFlushWheel();
    if ((uint32_t)TimerGetTicks() - dlg->inputGuardStart >= dlg->inputGuardMs && !AnyKeyIsDown()
        && MouseReadButtons() == 0) {
        dlg->inputGuarded = 0;
        dlg->needsUpdate = 1;
    }
    return true;
}

/* a box wholly outside the dialog's port rect: right of or below it, or above or left of its origin */
static bool BoxOutside(const Rect &box, const Rect &port)
{
    return box.right < 0 || box.left > port.right || box.bottom < 0 || box.top > port.bottom;
}

/* the front dialog's focused edit field, NULL when the focus is elsewhere or the dialog takes no input */
static ControlRecord *FocusedEditField(void)
{
    DialogPtr dlg = gCurDialog;
    ControlRecord *rec;

    if (dlg == NULL || !dlg->visible || DialogInputGuarded(dlg) || dlg->items == NULL)
        return NULL;
    if (dlg->editItem < 1 || dlg->editItem > dlg->items->Count())
        return NULL;
    rec = dlg->items->At(dlg->editItem);
    if (rec == NULL || rec->kind != kEditTextItem || BoxOutside(rec->box, dlg->portRect))
        return NULL;
    return rec;
}

/* Text input (and the input method) on only while an edit field has the focus: elsewhere the keys type their
   characters from the key presses, so an input method cannot take the letters the game uses as keys. */
static void UpdateTextInput(void)
{
    ControlRecord *rec = FocusedEditField();
    PlatRect area;

    if (rec == NULL) {
        PlatSetTextInput(0, NULL);
        return;
    }
    UI::Mapping screen(gGamePort.pix);
    UI::Mapping local(gCurDialog->port->pix);
    area.x = screen.X(gCurDialog->bounds.left) + local.X(rec->box.left);
    area.y = screen.Y(gCurDialog->bounds.top) + local.Y(rec->box.top);
    area.w = local.X(rec->box.right) - local.X(rec->box.left);
    area.h = local.Y(rec->box.bottom) - local.Y(rec->box.top);
    if (!PlatTextInputOn())
        ProcessSystemEvents();      /* keys SDL already holds still type their characters */
    PlatSetTextInput(1, &area);
}

/* the dialogs marked for an update drawn, then the screen's idle */
static void EndModalStep(void)
{
    int32_t found = 0;

    for (size_t i = 0; i < gDialogStack.size(); i++)
        found = found || gDialogStack[i]->needsUpdate;
    if (found != 0)
        DrawDialogs();
    UpdateTextInput();
    Screen::Idle();
}

enum class TabDirection : unsigned char { Forward, Backward };

/* moves the focus to the next focusable item whose box is not wholly outside the dialog and marks the dialog for a
   redraw; nothing without a focus, and the focus stays when no other item takes it */
static void NextTabItem(DialogPtr dlg, TabDirection direction)
{
    int32_t start = dlg->editItem;
    int32_t count = dlg->items->Count();

    if (start == 0)
        return;
    for (int32_t tries = 0; tries <= count; tries++) {
        if (direction == TabDirection::Forward)
            dlg->editItem = dlg->editItem < count ? dlg->editItem + 1 : 1;
        else
            dlg->editItem = dlg->editItem > 1 ? dlg->editItem - 1 : count;
        if (dlg->editItem == start)
            break;
        ControlRecord *next = dlg->items->At(dlg->editItem);
        if (next != nullptr && next->Focusable() && !BoxOutside(next->box, dlg->portRect))
            break;
    }
    dlg->needsUpdate = 1;
}

/* item itemNo is hit when it exists */
static void HitItem(DialogPtr dlg, int32_t itemNo, short *itemHit)
{
    ControlRecord *rec = dlg->items->At(itemNo);
    if (rec == nullptr)
        return;
    *itemHit = rec->itemNo;
    dlg->needsUpdate = 1;
}

/* a key for the focused item: a hit sets itemHit; a hit or a change marks the dialog for a redraw */
static void FocusKey(DialogPtr dlg, const KeyPress &press, short *itemHit)
{
    ControlRecord *focus = dlg->items->At(dlg->editItem);
    if (focus == nullptr)
        return;
    KeyResult result = focus->Key(press);
    if (result == KeyResult::Hit)
        *itemHit = focus->itemNo;
    if (result != KeyResult::Ignored)
        dlg->needsUpdate = 1;
}

/* the next key press this pass; false when none is waiting */
static bool TakeKey(KeyPress *press)
{
    bool gotKey = false;

    while (!gotKey && KeyboardTake(press)) {
        /* a held Return or Escape does not repeat */
        gotKey = !(press->repeat && (press->key == Key::Return || press->key == Key::KpEnter
                                     || press->key == Key::Escape));
    }
    return gotKey;
}

/* true when a click is waiting; it is taken */
static bool TakeClick(void)
{
    MouseReadButtons();
    if (MouseClicked == 0)
        return false;
    MouseClicked = 0;
    return true;
}

/* the caret's phase flips every 15 ticks; the front dialog is marked for a redraw then */
static void BlinkCaret(void)
{
    int32_t tick = ReadTick();

    if (tick > gBlinkTick) {
        gBlinkTick = tick + 15;
        gCaretPhase = (gCaretPhase == 0);
        if (gCurDialog != NULL)
            gCurDialog->needsUpdate = 1;
    }
}

/* the event, stamped with the time, handed to the dialog's filter; true when the filter took it, and the dialog is
   marked for a redraw then */
static bool FilterEvent(DialogPtr dlg, DialogEvent &event, short *itemHit)
{
    event.when = TickCount();
    if (RunFilter(dlg, event, itemHit) == 0)
        return false;
    dlg->needsUpdate = 1;
    return true;
}

/* a click: the item under it (a focusable one takes the focus), then the filter, then the item's tracking when the
   filter left the click; returns the item hit, or 0 */
static short ClickStep(DialogPtr dlg, int32_t mods)
{
    Point local = DialogMouse(dlg);
    short hit = 0;
    bool doubleClick = false;
    bool handled = false;
    ControlRecord *rec;

    // BUG (all versions): a click on empty space keeps the last item, so empty space then that item counts as a
    // double click
    rec = dlg->items->At(dlg->items->Count());
    for (int32_t j = 1; j <= dlg->items->Count(); j++) {
        rec = dlg->items->At(j);
        if (PtInRect(local.h, local.v, &rec->box)) {
            hit = rec->itemNo;
            if (rec->Focusable()) {
                dlg->editItem = rec->itemNo;
                dlg->needsUpdate = 1;
            }
            break;
        }
    }
    uint32_t doubleClickTicks = TimerGetTickRate() / 2;
    if (TimerGetTicks() - gClickTime < doubleClickTicks) {
        // BUG (all versions): the last click's item and dialog are compared by address, even once freed
        if (gClickItem == rec && gClickDialog == dlg)
            doubleClick = true;
    }
    gClickTime = TimerGetTicks();
    gClickItem = rec;
    gClickDialog = dlg;
    if (dlg->eventProc != NULL) {
        DialogEvent event = {};
        short found = hit;

        event.where = local;
        event.mods = mods;
        event.what = DialogInput::Click;
        handled = FilterEvent(dlg, event, &hit);
        if (!handled)
            hit = found;
    }
    if (hit != 0 && !handled) {
        if (!rec->Track(doubleClick))
            hit = 0;
        if (hit != 0) {
            dlg->editItem = rec->itemNo;
            dlg->needsUpdate = 1;
        }
    }
    return hit;
}

/* a key: the filter first; a key it left moves the focus (Tab), hits the default item (Return), does nothing
   (Escape) or goes to the focused item; returns the item hit, or 0 */
static short KeyStep(DialogPtr dlg, const KeyPress &press)
{
    short hit = 0;
    bool handled = false;

    if (dlg->eventProc != NULL) {
        DialogEvent event = {};

        event.where = DialogMouse(dlg);
        event.what = DialogInput::Key;
        event.press = press;
        handled = FilterEvent(dlg, event, &hit);
        if (handled) {
            if (press.kind == PressKind::Key)
                KeyboardDropKeyText(press);
        } else {
            hit = 0;
        }
    }
    if (!handled && !press.IsModifier()) {
        if (press.Is(Key::Tab)) {
            NextTabItem(dlg, (press.mods & kModShift) != 0 ? TabDirection::Backward : TabDirection::Forward);
        } else if (press.IsReturn()) {
            HitItem(dlg, dlg->defaultItem, &hit);
        } else if (press.Is(Key::Escape)) {
            /* Escape is taken and does nothing */
        } else {
            FocusKey(dlg, press, &hit);
        }
    }
    return hit;
}

/* no input: an idle event for the filter; returns the item hit, or 0 */
static short IdleStep(DialogPtr dlg)
{
    short hit = 0;

    if (dlg->eventProc != NULL) {
        DialogEvent event = {};

        event.what = DialogInput::Idle;
        event.where = DialogMouse(dlg);
        if (!FilterEvent(dlg, event, &hit))
            hit = 0;
    }
    return hit;
}

/* one pass of a modal dialog: a click, a key or an idle event handled; *itemHit is the item hit, or 0 */
void ModalDialog(short *itemHit)
{
    DialogPtr dlg = gCurDialog;
    int32_t mods = GetKeyModifiers();
    KeyPress press;
    bool gotKey;
    bool clicked;

    HandleIntroMusic(0);
    gotKey = TakeKey(&press);
    clicked = TakeClick();
    BlinkCaret();
    if (HoldInputGuard(dlg)) {
        *itemHit = 0;
        EndModalStep();
        return;
    }
    // BUG (all versions): a key popped above is lost when a click is taken in its place.
    if (clicked)
        *itemHit = ClickStep(dlg, mods);
    else if (gotKey)
        *itemHit = KeyStep(dlg, press);
    else
        *itemHit = IdleStep(dlg);
    EndModalStep();
}

/* caret and selection kept */
// FUNCTION: EVNOVA 0x004d0610
void SetControlTextKeepSelection(ControlPtr ctl, const char *text)
{
    int32_t selStart;
    int32_t selEnd;
    int32_t caret;

    if (ctl == NULL)
        return;
    selStart = ctl->minValue;
    selEnd = ctl->maxValue;
    caret = ctl->value;
    SetControlText(ctl, text);
    ctl->minValue = selStart;
    ctl->maxValue = selEnd;
    ctl->value = caret;
}

/* a dialog's port, as it is drawn now, onto the screen at the dialog's place */
static void ShowDialogOnScreen(DialogPtr dlg)
{
    UI::Painter(UI::Surface::Screen()).Copy(UI::Surface::Dialog(dlg), dlg->portRect, dlg->bounds);
}

/* draws the dialog on its target (paper, an ink frame, its shown items in order), then its update proc, then
   puts it on the screen; nothing for an invisible one */
void DrawDialog(DialogPtr dlg)
{
    void (*updateProc)(void);
    CGrafPtr savedPort;

    if (dlg->visible != 0) {
        if (gWind == NULL)
            SetupWind();
        GetPort(&savedPort);
        updateProc = (void (*)(void))dlg->updateProc;
        {
            UI::Painter p(UI::Surface::Dialog(dlg));

            dlg->needsUpdate = 0;
            p.Fill(dlg->portRect, dlg->items->colours.paper);
            p.Frame(dlg->portRect, dlg->items->colours.ink);
            for (int32_t i = 1; i <= dlg->items->Count(); i++) {
                ControlRecord *item = dlg->items->At(i);
                if (item->enabled != 0)
                    item->Draw(p);
            }
            if (updateProc != NULL)
                updateProc();
        }
        ShowDialogOnScreen(dlg);
        SetPort(savedPort);
        ScreenEndScene();
    }
}

/* the first `count' dialogs of the stack drawn and shown, the first opened first; invisible ones skipped */
static void DrawStack(size_t count)
{
    for (size_t i = 0; i < count && i < gDialogStack.size(); i++)
        DrawDialog(gDialogStack[i]);
}

void DrawDialogs(void)
{
    DrawStack(gDialogStack.size());
}

// FUNCTION: EVNOVA 0x004d16f0
void nv_UpdateDialogWindow(int all)
{
    DialogPtr dlg;
    DialogPtr cur;

    if (all != 0) {
        for (size_t i = 0; i < gDialogStack.size(); i++) {
            dlg = gDialogStack[i];
            if (dlg->visible != 0)
                ShowDialogOnScreen(dlg);
        }
    } else {
        cur = gCurDialog;
        if (cur->visible != 0)
            ShowDialogOnScreen(cur);
    }
    ScreenEndScene();
}

// FUNCTION: EVNOVA 0x004d17b0
CWindowPtr FrontWindow(void *window)
{
    return gWind;
}

// FUNCTION: EVNOVA 0x004d17c0
CGrafPtr GetDialogPort(DialogPtr dlg)
{
    CGrafPtr port;

    if (dlg == NULL)
        port = NULL;
    else
        port = dlg->port;
    return port;
}

/* its fit shows the dialog one to one from its corner, so PortMouse reads it */
Point DialogMouse(DialogPtr dlg)
{
    return PortMouse(dlg->port->pix, dlg->bounds.left, dlg->bounds.top);
}

/* in the current dialog's coordinates */
// FUNCTION: EVNOVA 0x004d17e0
void GetMouse(Point *pt)
{
    *pt = DialogMouse(gCurDialog);
}

void RedrawDialogs(void)
{
    if (gPause != 0)
        MainScreenUpdate(1);
    else if (gSpriteWorld != NULL)
        RefreshSAT();
    if (!gDialogStack.empty())
        DrawStack(gDialogStack.size());
}

// FUNCTION: EVNOVA 0x004d1890
void SetDialogVisible(DialogPtr dlg, unsigned char value)
{
    dlg->visible = value;
    RedrawDialogs();
    ScreenEndScene();
}

/* a new target at the new size, black until the dialog is drawn again */
void SizeDialogWindow(DialogPtr dlg, short width, short height, char update)
{
    if (dlg->portRect.right == width && dlg->portRect.bottom == height)
        return;
    dlg->bounds.right = dlg->bounds.left + width;
    dlg->bounds.bottom = dlg->bounds.top + height;
    FitDialogToScreen(dlg);
    dlg->portRect.top = dlg->bounds.top;
    dlg->portRect.left = dlg->bounds.left;
    dlg->portRect.bottom = dlg->bounds.bottom;
    dlg->portRect.right = dlg->bounds.right;
    OffsetRect(&dlg->portRect, -dlg->bounds.left, -dlg->bounds.top);
    dlg->port->pix.bounds.right = dlg->port->pix.bounds.left + width;
    dlg->port->pix.bounds.bottom = dlg->port->pix.bounds.top + height;
    dlg->port->pix.width = width;
    dlg->port->pix.height = height;
    dlg->portBounds.right = dlg->portBounds.left + width;
    dlg->portBounds.bottom = dlg->portBounds.top + height;
    UI::ScaleUIPort(dlg->port);
    UI::Canvas::MakeNewTarget(dlg->port);
    if (update)
        dlg->needsUpdate = 1;
}

// FUNCTION: EVNOVA 0x004d1a30
void OffsetDialogWindow(DialogPtr dlg, short dh, short dv, char redraw)
{
    OffsetRect(&dlg->bounds, dh, dv);
    FitDialogToScreen(dlg);
    dlg->needsUpdate = 1;
}

#define kMinCellBytes ((int32_t)1)   /* the list's text storage never shrinks below its first allocation */

// FUNCTION: EVNOVA 0x004d1a60
ScrollRec **nv_NewDialog(const Rect *rView, const Rect *dataBounds,
                         Point cellSize, ListDrawProcPtr drawProc, CGrafPtr port,
                         unsigned char hasScrollBar)
{
    ScrollRec **list;
    Rect *r;
    Point *p;

    list = (ScrollRec **)AllocAHandle2(sizeof(ScrollRec), 0);
    memset(*list, 0, sizeof(ScrollRec));
    (*list)->port = port;
    r = &(*list)->rView;
    r->top = rView->top;
    r->left = rView->left;
    r->bottom = rView->bottom;
    r->right = rView->right;
    r = &(*list)->dataBounds;
    r->top = dataBounds->top;
    r->left = dataBounds->left;
    r->bottom = dataBounds->bottom;
    r->right = dataBounds->right;
    /* the exe writes the cell size through a Point pointer: any other
       spelling costs 3.9 points */
    p = &(*list)->cellSize;
    p->v = cellSize.v;
    p->h = cellSize.h;
    (*list)->drawProc = drawProc;
    (*list)->hasScrollBar = hasScrollBar;
    (*list)->drawIt = 0;
    (*list)->cells = (char **)AllocAHandle2(kMinCellBytes, 0);
    (*list)->cellArray = (int32_t *)AllocAPointer(((*list)->dataBounds.bottom + 1) * sizeof(int32_t));
    (*list)->maxIndex = 0;
    return list;
}

// FUNCTION: EVNOVA 0x004d1b40
void LDispose(ScrollRec **list)
{
    if ((*list)->cells != NULL)
        DeallocAHandle((*list)->cells);
    if ((*list)->cellArray != NULL)
        DeallocAPointer((*list)->cellArray);
    DeallocAHandle(list);
}

// FUNCTION: EVNOVA 0x004d1b70
void LSetDrawingMode(char value, ScrollRec **list)
{
    (*list)->drawIt = value;
}

/* LSetCell (mac _LSetCell, a Carbon import). */
// FUNCTION: EVNOVA 0x004d1b80
void LSetCell(void *text, int32_t length, Point cell, ScrollRec **rec)
{
    int32_t lineNo;
    int32_t start;
    int32_t delta;
    int32_t k;
    int32_t next;

    start = (*rec)->cellArray[lineNo = cell.v];
    next = cell.v + 1;
    delta = length - ((*rec)->cellArray[next] - start);
    if (delta == 0) {
        if (length != 0)
            memcpy(*(*rec)->cells + start, text, length);
        return;
    }
    (*rec)->maxIndex += delta;
    if (delta > 0)
        (*rec)->cells = ResizeAHandle((*rec)->cells, (*rec)->maxIndex);
    if (cell.v != (*rec)->dataBounds.bottom - 1) {
        char *tail;

        tail = *(*rec)->cells + (*rec)->cellArray[cell.v + 1];
        memmove(tail + delta, tail,
                (*rec)->maxIndex - delta - (*rec)->cellArray[cell.v + 1]);
    }
    if (delta < 0)
        (*rec)->cells = ResizeAHandle((*rec)->cells, std::max((*rec)->maxIndex, kMinCellBytes));
    if (length != 0)
        memcpy(*(*rec)->cells + (*rec)->cellArray[lineNo], text, length);
    for (k = next; k <= (*rec)->dataBounds.bottom; k++)
        (*rec)->cellArray[k] += delta;
}

// FUNCTION: EVNOVA 0x004d1cd0
void LSetSelect(int track, Point pt, ScrollRec **list)
{
    Point *hp;

    if (track == 0) {
        (*list)->lastClick.h = (*list)->lastClick.v = -1;
    } else {
        hp = &(*list)->lastClick;
        hp->v = pt.v;
        hp->h = pt.h;
    }
    LUpdate(list);
}

// FUNCTION: EVNOVA 0x004d1d10
char LGetSelect(int32_t unused, Point *pt, ScrollRec **list)
{
    int same;

    same = 0;
    if (pt->h == (*list)->lastClick.h && pt->v == (*list)->lastClick.v)
        same = 1;
    return same;
}

/* scrolls the selected row into view */
// FUNCTION: EVNOVA 0x004d1d40
void LAutoScroll(ScrollRec **h)
{
    int32_t page;
    int32_t sel;
    ScrollRec *sc;
    int32_t scroll;

    sc = *h;
    page = (sc->rView.bottom - sc->rView.top) / sc->cellSize.v;
    sel = sc->lastClick.v;
    if (page >= sc->dataBounds.bottom)
        return;
    if (sel == -1)
        return;
    scroll = sc->scroll;
    if (sel >= scroll && sel < scroll + page)
        return;
    LScroll(0, (sel - scroll), h);
}

// FUNCTION: EVNOVA 0x004d1db0
char LClick(Point where, short modifiers, ScrollRec **h)
{
    Rect r;
    int32_t t;
    int32_t line;
    int32_t thumb;

    SetRect(&r, 0, 0, 15, (*h)->rView.bottom - (*h)->rView.top);
    OffsetRect(&r, (*h)->rView.right, (*h)->rView.top);
    if ((*h)->hasScrollBar == 0 || PtInRect(where.h, where.v, &r) == 0) {
        line = (where.v - (*h)->rView.top) / (*h)->cellSize.v + (*h)->scroll;
        (*h)->lastClick.h = 0;
        (*h)->lastClick.v = line;
    } else {
        t = ((*h)->rView.bottom - (*h)->rView.top) / (*h)->cellSize.v;
        if (where.v < r.top + 15) {
            (*h)->scroll -= 1;
        } else if (where.v > r.bottom - 15) {
            (*h)->scroll += 1;
        } else {
            thumb = ((*h)->scroll
                    * (((*h)->rView.bottom - (*h)->rView.top - 45)
                       / (float)((*h)->dataBounds.bottom - t))
                    + 15.0f + (*h)->rView.top);
            if (where.v < thumb)
                (*h)->scroll -= t;
            else if (where.v > thumb + 15)
                (*h)->scroll += t;
        }
        if ((*h)->scroll > (*h)->dataBounds.bottom - t)
            (*h)->scroll = (*h)->dataBounds.bottom - t;
        if ((*h)->scroll < 0)
            (*h)->scroll = 0;
    }
    return 0;
}

// FUNCTION: EVNOVA 0x004d1f50
void GetListCellRect(Rect *box, Point cell, ScrollRec **h)
{
    SetRect(box, 0, (*h)->cellSize.v * cell.v, (*h)->cellSize.h, (*h)->cellSize.v * (cell.v + 1));
    OffsetRect(box, 0, (*h)->cellSize.v * (*h)->scroll); /* BUG: adds the scroll; the screen row subtracts it */
    OffsetRect(box, (*h)->rView.left, (*h)->rView.top);
}

/* clamped to the last full page */
// FUNCTION: EVNOVA 0x004d1fb0
void LScroll(int32_t unused, short delta, ScrollRec **h)
{
    ScrollRec *sc;
    int32_t limit;

    if ((*h)->hasScrollBar == 0)
        return;
    (*h)->scroll += delta;
    limit = (*h)->dataBounds.bottom - ((*h)->rView.bottom - (*h)->rView.top) / (*h)->cellSize.v;
    if ((*h)->scroll > limit)
        (*h)->scroll = limit;
    sc = *h;
    if (sc->scroll < 0)
        sc->scroll = 0;
}

// FUNCTION: EVNOVA 0x004d2010
void LUpdate(void *list)
{
    Rect *vr;
    int32_t i;
    int32_t t;
    short mid;
    ScrollRec **h;
    int32_t last;
    int32_t line;
    ScrollRec *lp;
    int32_t j;
    int32_t cellH;
    int32_t start;
    Point cell;
    Rect r;
    Rect r2;
    int32_t len;
    int nextRow;
    float scale;

    h = (ScrollRec **)list;
    if ((*h)->drawIt == 0 || (*h)->drawProc == NULL)
        return;
    cellH = (unsigned short)(*h)->cellSize.v;
    t = ((*h)->rView.bottom - (*h)->rView.top) / (short)cellH;
    line = (*h)->scroll;
    last = line + t;
    if (last > (*h)->dataBounds.bottom)
        last = (*h)->dataBounds.bottom;
    SetRect(&r, 0, 0, (*h)->cellSize.h, (short)cellH);
    OffsetRect(&r, (*h)->rView.left, (*h)->rView.top);
    while (line < last) {
        nextRow = line + 1;
        cell.h = 0;
        cell.v = line;
        lp = *h;
        start = lp->cellArray[line];
        len = -start + lp->cellArray[nextRow];
        lp->drawProc(1, lp->lastClick.v == line, &r, &cell, start, len, h);
        line++;
        OffsetRect(&r, 0, (*h)->cellSize.v);
    }
    if ((*h)->hasScrollBar != 0) {
        UI::Painter p(UI::Painter::ListSurface());

        vr = &(*h)->rView;
        CopyRect(&r, vr);
        r.left = r.right;
        r.right = r.left + 15;
        p.Frame(r, redRGB);
        CopyRect(&r2, &r);
        r2.top += 15;
        r2.bottom -= 15;
        p.Frame(r2, redRGB);
        scale = (r2.bottom - r2.top - 15) / (float)((*h)->dataBounds.bottom - t);
        r2.bottom = r2.top + 15;
        InsetRect(&r2, 1, 1);
        OffsetRect(&r2, 0, ((*h)->scroll * scale));
        p.Frame(r2, redRGB);
        for (i = 0, j = 0; i < 4; i++, j += 2)
            p.Line(r2.left + 3, r2.top + 3 + j, r2.left + 10, r2.top + 3 + j, redRGB);
        CopyRect(&r2, &r);
        r2.bottom = r2.top + 15;
        InsetRect(&r2, 1, 1);
        mid = (r2.left + r2.right) / 2;
        p.Line(r2.left, r2.bottom, mid, r2.top, redRGB);
        p.Line(mid, r2.top, r2.right, r2.bottom, redRGB);
        CopyRect(&r2, &r);
        r2.top = r2.bottom - 15;
        InsetRect(&r2, 1, 1);
        mid = (r2.left + r2.right) / 2;
        p.Line(r2.left, r2.top, mid, r2.bottom, redRGB);
        p.Line(mid, r2.bottom, r2.right, r2.top, redRGB);
    }
}

/* The window procedure (win 0x004d2440, WinGameWndProc), its part of the events (runtime/burgerkbwin.cpp has
   the rest). Gone with the Win32 window: the fixed window size (WM_GETMINMAXINFO), the palette, and WM_PAINT's
   redraw -- the platform shows the last frame again. */

/* the window gained (1) or lost (0) the keyboard */
void WinGameActivate(int on)
{
    Win95ApplsActive = on;
    KeyboardFlush();
    if (Win95ApplsActive != 0 && gWind != NULL)
        gNeedUpdateFlag = 1;
    if (Win95ApplsActive != 0)
        SwitchedIn();
    else
        SwitchedOut();
    HandleIntroMusic(0);
}

void WinGameMinimized(void)
{
    Win95ApplsActive = 0;
    HandleIntroMusic(0);
}

/* the window went full screen or back (the Preferences, Alt+Enter, the window system): the next start opens so */
void WinGameWindowMode(int windowed)
{
    if (settings.runInWindow == (windowed != 0))
        return;
    settings.runInWindow = windowed != 0;
    SavePrefs();
}

/* the user asked to close the window or quit */
void WinGameClose(void)
{
    if (gameLoaded != 0 && screenFaded == 0)
        closeRequested = 1;
}

/* a key went down or up, or the mouse did something */
void WinGameInputSeen(void)
{
    HandleIntroMusic(0);
}

// FUNCTION: EVNOVA 0x004d28b0
void ShutdownWinGame(void)
{
    if (Screen::Get().width != 0) {
        UI::Painter(UI::Surface::Screen()).Fill(gGamePort.pix.bounds, UI::kBlack);
        UpdateAndPageFlip();
        ReleaseVideo();
    }
}

/* The platform layer comes up and makes the window, hidden until the display mode is set. */
// FUNCTION: EVNOVA 0x004d2950
void CreateGameWindow(void)
{
    if (PlatInit() != 0)
        Fatal("Can't register my game class");
    atexit(PlatQuit);
    if (PlatVideoCreateWindow("EV Nova") != 0)
        Fatal("Can't allocate my window");
}
