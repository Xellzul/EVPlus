/* dialogitems.cpp -- the dialog items: built from their resources, drawn through the Painter, their clicks and keys */
#include <ctype.h>
#include <string.h>
#include <algorithm>
#include "game.h"
#include "render.h"
#include "uiscale.h"
#include "screen.h"
#include "sound.h"
#include "dialogs.h"
#include "dialogitems.h"
#include "endianswap.h"
#include "painter.h"
#include "canvas.h"
#include "text.h"

namespace {

/* the CNTL procIDs of the pop-up control: entries from its MENU, and with the res-menu variant then the names of
   the refCon's resource type */
constexpr short kPopUpMenuProc = 1008;
constexpr short kPopUpUseResMenu = 4;
constexpr short kPopUpResMenuProc = kPopUpMenuProc + kPopUpUseResMenu;

/* CNTL: an 8-byte bounds rect, value, visible, max, min, procID, a 4-byte refCon, the title */
constexpr size_t kCntlMin = 0x0e;               /* a pop-up's MENU id */
constexpr size_t kCntlProcID = 0x10;
constexpr size_t kCntlRefCon = 0x12;            /* a res-menu pop-up's resource type */
constexpr size_t kCntlTitle = 0x16;

/* MENU: id, width, height, procID, filler, 4 bytes of enable flags, the title, the entries, a 0 byte */
constexpr size_t kMenuTitle = 0x0e;
constexpr size_t kMenuEntryTail = 4;            /* icon, key, mark, style after each entry's text */

/* the font a click on an edit field is measured in: font 0 at 12, bold; Style::System bold draws in the same font
   while font 0 has a face */
constexpr short kItemFont = 0;
constexpr short kItemFontSize = 12;
constexpr short kItemFace = 1;

/* a check box */
constexpr short kCheckBoxSize = 17;
constexpr short kCheckMarkInset = 3;
constexpr short kCheckBoxLabelX = 20;           /* the label's left, from the box's */
constexpr short kCheckBoxBaselineDrop = 5;      /* the label's baseline below the item's middle */

/* an edit field */
constexpr short kEditTextInset = 3;             /* the text from the box's left, top and right */
constexpr short kEditSelectionInset = 1;
constexpr short kEditCaretInset = 2;            /* the caret's left, before the text's own advance */
constexpr short kEditCaretBottom = 4;           /* the caret's bottom above the box's, before the pen's height */

/* a pop-up */
constexpr short kPopUpTitleWidth = 100;         /* the title's part of the box; the menu part is right of it */
constexpr short kPopUpTitleInset = 5;
constexpr short kPopUpRowHeight = 20;
constexpr short kPopUpHiliteInset = 2;
constexpr short kPopUpHiliteHeight = kPopUpRowHeight - 2;
constexpr short kPopUpEntryMargin = 3;          /* right of a row's text; also widens the open menu */
constexpr short kPopUpMenuEntryMargin = 4;      /* right of the open menu's text */
constexpr short kPopUpMenuWidthPad = 8;

/* the dotted focus frame inside a button's or pop-up's box */
constexpr short kFocusInset = 3;

/* a text box's bottom below the baseline */
constexpr short kTextDescent = 3;

/* the baseline of a pop-up row's text, below the row's top */
short PopUpRowBaseline(short textSize)
{
    return (textSize + kPopUpRowHeight) / 2 - 1;
}

/* the highlight of a pop-up row in area, the row starting at rowTop */
Rect PopUpRowHilite(const Rect &area, short rowTop)
{
    Rect hilite;
    hilite.left = area.left + kPopUpHiliteInset;
    hilite.right = area.right - kPopUpHiliteInset;
    hilite.top = rowTop + kPopUpHiliteInset;
    hilite.bottom = hilite.top + kPopUpHiliteHeight;
    return hilite;
}

/* fills a pop-up from MENU menuID, then (if resType != 0) with the listed names of that type's resources; false
   when the MENU is missing; reads stop at the MENU's end */
bool LoadPopUpEntries(DialogItem::PopUp &pop, short menuID, uint32_t resType)
{
    Handle menuRes = GetResource(kMENUType, menuID);
    if (menuRes == nullptr)
        return false;
    LockAHandle(menuRes);
    const unsigned char *menu = (const unsigned char *)*menuRes;
    size_t size = GetAHandleSize(menuRes);
    if (size > kMenuTitle && size - (kMenuTitle + 1) >= menu[kMenuTitle]) {
        size_t offset = kMenuTitle + 1 + menu[kMenuTitle];
        while (offset < size && menu[offset] != 0) {
            size_t entrySize = 1 + menu[offset] + kMenuEntryTail;
            if (size - offset < entrySize)
                break;
            pop.entries.push_back(FromPascalToNul(menu + offset));
            offset += entrySize;
        }
    }
    if (resType != 0) {
        int32_t count = CountResources(resType);
        for (int32_t i = 0; i < count; i++) {
            Handle res = GetIndResource(resType, (short)(i + 1));
            if (res == nullptr)
                continue;
            short id;
            uint32_t type;
            Str255 name;
            name[0] = 0;
            GetResInfo(res, &id, &type, name);
            if (IsListedResourceName(name))
                pop.entries.push_back(FromPascalToNul(name));
            ReleaseResource(res);
        }
    }
    ReleaseResource(menuRes);
    return true;
}

/* makes a pop-up from CNTL cntlID and its MENU; NULL for another procID or a missing CNTL or MENU; reads stop at
   the CNTL's end */
std::unique_ptr<DialogItem::PopUp> LoadPopUp(short cntlID)
{
    Handle cntlRes = GetResource(kCNTLType, cntlID);
    if (cntlRes == nullptr)
        return nullptr;
    LockAHandle(cntlRes);
    const unsigned char *cntl = (const unsigned char *)*cntlRes;
    size_t size = GetAHandleSize(cntlRes);
    if (size < kCntlTitle + 1 || size - (kCntlTitle + 1) < cntl[kCntlTitle]) {
        ReleaseResource(cntlRes);
        return nullptr;
    }
    short menuID = BigEndianShort(cntl + kCntlMin);
    short procID = BigEndianShort(cntl + kCntlProcID);
    uint32_t refCon = BigEndianLong(cntl + kCntlRefCon);
    std::string title = FromPascalToNul(cntl + kCntlTitle);
    ReleaseResource(cntlRes);
    if (procID != kPopUpMenuProc && procID != kPopUpResMenuProc)
        return nullptr;
    auto pop = std::make_unique<DialogItem::PopUp>();
    if (!LoadPopUpEntries(*pop, menuID, procID == kPopUpResMenuProc ? refCon : 0))
        return nullptr;
    pop->text = title;
    pop->hasText = true;
    return pop;
}

/* a logical x on the current port in its device pixels */
int DeviceX(int logical)
{
    return CurrentGrafPort != nullptr ? UI::Mapping(CurrentGrafPort->pix).X(logical) : logical;
}

/* while it lives the dialog's port is current and set to the items' font; both are put back after */
class ItemFontScope {
public:
    explicit ItemFontScope(DialogPtr dlg) : port(dlg->port)
    {
        GetPort(&previous);
        if (port == nullptr)
            return;
        SetPort(port);
        font = port->txFont;
        face = port->txFace;
        size = port->txSize;
        TextFace(kItemFace);
        TextSize(kItemFontSize);
        TextFont(kItemFont);
    }
    ~ItemFontScope()
    {
        if (port != nullptr) {
            TextFace(face);
            TextSize(size);
            TextFont(font);
        }
        SetPort(previous);
    }
    ItemFontScope(const ItemFontScope &) = delete;
    ItemFontScope &operator=(const ItemFontScope &) = delete;

private:
    CGrafPtr port;
    CGrafPtr previous;
    short font = 0;
    short face = 0;
    short size = 0;
};

/* a button or check box held down: drawn as pressed while the mouse is inside; true when released inside */
bool TrackPress(ControlRecord &item, Point where, int32_t pressed)
{
    DialogPtr dlg = item.owner;
    int32_t before = item.value;
    Point last = where;

    item.value = pressed;
    DrawDialog(dlg);
    do {
        Point mouse;
        GetGlobalMouse(&mouse);
        if (mouse.h != last.h || mouse.v != last.v) {
            bool inside = PtInRect(mouse.h - dlg->bounds.left, mouse.v - dlg->bounds.top, &item.box);
            item.value = inside ? pressed : before;
            DrawDialog(dlg);
            last = mouse;
        }
        Screen::Idle();
        KeyboardKbhit();
    } while (MouseReadButtons() != 0);
    return item.value != before;
}

/* the System style, bold: the items' text */
UI::TextSpec ItemText(const RGBColor &colour)
{
    return { UI::Style::System, colour, true };
}

const DialogColours &Colours(const ControlRecord &item)
{
    return item.owner->items->colours;
}

/* the box of text on a baseline */
// FUNCTION: EVNOVA 0x004d0b70
Rect MeasureTextBox(const std::string &text, short left, short baseline)
{
    int32_t width = MeasureCString(text.c_str());
    int32_t height = MeasureWrappedText(text.c_str(), (int)strlen(text.c_str()), width);
    Rect box;
    box.top = (baseline + kTextDescent) - height;
    box.left = left;
    box.bottom = baseline + kTextDescent;
    box.right = left + width;
    return box;
}

/* an optional fill, then the top and left edges in one colour and the bottom and right in another */
// FUNCTION: EVNOVA 0x004d0a50
void DrawBevel(UI::Painter &p, const Rect &r, const RGBColor *fill, const RGBColor &topLeft,
               const RGBColor &bottomRight)
{
    if (fill != nullptr)
        p.Fill(r, *fill);
    p.Line(r.left + 1, r.top + 1, r.right - 1, r.top + 1, topLeft);
    p.Line(r.left + 1, r.top + 1, r.left + 1, r.bottom - 1, topLeft);
    p.Line(r.right - 2, r.bottom - 2, r.left + 1, r.bottom - 1, bottomRight);
    p.Line(r.right - 2, r.bottom - 2, r.right - 1, r.top + 1, bottomRight);
}

// FUNCTION: EVNOVA 0x004d0bd0
void DrawDottedFrame(UI::Painter &p, const Rect &r, const RGBColor &colour)
{
    unsigned int step = 0;

    for (int x = r.left; x < r.right; x++, step++) {
        if ((step & 1) != 0) {
            p.Line(x, r.top, x + 1, r.top, colour);
            p.Line(x, r.bottom, x + 1, r.bottom, colour);
        }
    }
    step = 0;
    for (int y = r.top; y < r.bottom; y++, step++) {
        if ((step & 1) == 0) {
            if (step == 9)     // BUG (all versions): never fires
                step = 0;
        } else {
            p.Line(r.left, y, r.left, y + 1, colour);
            p.Line(r.right, y, r.right, y + 1, colour);
        }
    }
    p.Line(r.right - 1, r.bottom - 1, r.right, r.bottom, colour);
}

/* the dotted focus frame inside a button's or pop-up's box, a pixel further in at the right and bottom */
void DrawFocusInside(UI::Painter &p, const Rect &box, const RGBColor &colour)
{
    Rect focus = box;
    InsetRect(&focus, kFocusInset, kFocusInset);
    focus.right -= 1;
    focus.bottom -= 1;
    DrawDottedFrame(p, focus, colour);
}

/* the open menu: bevel, entries from the right, entry litEntry (from 1) highlighted */
void DrawPopUpMenu(UI::Painter &p, const DialogColours &colours, const std::vector<std::string> &entries,
                   const Rect &menu, int32_t scroll, int32_t litEntry)
{
    UI::TextSpec spec = { UI::Style::Small, colours.ink };
    UI::TextSpec litSpec = { UI::Style::Small, colours.pressedInk };

    DrawBevel(p, menu, &colours.face, colours.light, colours.dark);
    for (int32_t row = 0; row < (int32_t)entries.size(); row++) {
        short width = p.Measure(entries[row], spec) + kPopUpMenuEntryMargin;
        short rowTop = (short)(menu.top - scroll + row * kPopUpRowHeight);
        short v = (short)(rowTop + PopUpRowBaseline(CurrentGrafPort->txSize));
        p.Text(menu.right - width, v, entries[row], spec);
        if (row == litEntry - 1) {
            Rect hilite = PopUpRowHilite(menu, rowTop);
            Rect deviceHilite = UI::Mapping(CurrentGrafPort->pix).DeviceRect(hilite);
            p.Fill(hilite, colours.hilite);
            p.Text(menu.right - width, v, entries[row], litSpec, menu, &deviceHilite);
        }
    }
    DrawBevel(p, menu, nullptr, colours.light, colours.dark);
}

}

ControlRecord *DialogItems::At(int32_t itemNo) const
{
    if (itemNo < 1 || itemNo > Count())
        return nullptr;
    return items[itemNo - 1].get();
}

ControlRecord *DialogItems::Add(std::unique_ptr<ControlRecord> item)
{
    items.push_back(std::move(item));
    return items.back().get();
}

ControlRecord *MakeItem(DialogPtr dlg, const LayoutItem &entry)
{
    std::unique_ptr<ControlRecord> item;
    int32_t builtKind = static_cast<int32_t>(entry.kind);
    short resID = entry.hasResID ? entry.resID : 0;
    int32_t startValue = 0;
    int32_t maxValue = 1;

    switch (entry.kind) {
    case ItemKind::User:
        item = std::make_unique<DialogItem::UserItem>();
        break;
    case ItemKind::Button:
        item = std::make_unique<DialogItem::PushButton>();
        break;
    case ItemKind::CheckBox:
    case ItemKind::Radio:
        item = std::make_unique<DialogItem::CheckBox>();
        builtKind = kCheckBoxItem;
        break;
    case ItemKind::StaticText:
        item = std::make_unique<DialogItem::StaticText>();
        break;
    case ItemKind::EditText:
        item = std::make_unique<DialogItem::EditText>();
        maxValue = 0;
        break;
    case ItemKind::Control:
        startValue = resID;
        if (entry.hasResID)
            item = LoadPopUp(resID);
        if (item != nullptr) {
            builtKind = kPopUpItem;
            startValue = 1;
        } else {
            item = std::make_unique<DialogItem::UnloadedControl>();
        }
        break;
    case ItemKind::Icon: {
        auto icon = std::make_unique<DialogItem::IconItem>();
        startValue = resID;
        icon->icon = entry.hasResID ? GetCIcon(resID) : nullptr;
        item = std::move(icon);
        break;
    }
    case ItemKind::Picture: {
        auto pict = std::make_unique<DialogItem::PictureItem>();
        startValue = resID;
        pict->pic = entry.hasResID ? GetPicture(resID) : nullptr;
        item = std::move(pict);
        break;
    }
    default:
        // BUG (all versions): a help or unknown item gets no record, so later items are numbered one lower
        return nullptr;
    }
    item->kind = builtKind;
    item->itemNo = dlg->items->Count() + 1;
    item->value = startValue;
    item->minValue = 0;
    item->maxValue = maxValue;
    item->box = entry.box;
    item->owner = dlg;
    if (IsTextKind(entry.kind)) {
        item->text = entry.text;
        item->hasText = true;
    }
    ControlRecord *added = dlg->items->Add(std::move(item));
    dlg->itemCount = dlg->items->Count();
    return added;
}

namespace DialogItem {

PictureItem::~PictureItem()
{
    if (pic != nullptr)
        QDReleaseResource(pic);
}

IconItem::~IconItem()
{
    if (icon != nullptr)
        DisposeCIcon(icon);
}

/* released inside: a hit, and the button is up again */
bool PushButton::Track(Point where, bool)
{
    if (!TrackPress(*this, where, 1))
        return false;
    value = 0;
    return true;
}

KeyResult PushButton::Key(int32_t ch, int32_t)
{
    return ch == ' ' ? KeyResult::Hit : KeyResult::Ignored;
}

/* released inside: a hit, and the box stays toggled */
bool CheckBox::Track(Point where, bool)
{
    return TrackPress(*this, where, value == 0);
}

KeyResult CheckBox::Key(int32_t ch, int32_t)
{
    if (ch != ' ')
        return KeyResult::Ignored;
    value = (value == 0);
    return KeyResult::Redraw;
}

/* puts the caret under the click by device widths; a double click selects all */
bool EditText::Track(Point where, bool doubleClick)
{
    if (!hasText)
        return true;
    /* measured on the dialog's port, at its scale */
    ItemFontScope measuring(owner);
    int32_t &selStart = minValue;
    int32_t &selEnd = maxValue;
    int32_t x = DeviceX(where.h - owner->bounds.left) - DeviceX(box.left + kEditCaretInset);
    int32_t length = (int32_t)text.size();
    if (doubleClick) {
        selStart = 0;
        selEnd = length;
        return true;
    }
    selStart = length;
    selEnd = length;
    for (int32_t pos = 0; pos < length; pos++) {
        if (x < TextDeviceWidth(text.c_str(), pos + 1)) {
            selStart = pos;
            selEnd = pos;
            break;
        }
    }
    return true;
}

/* every key is a hit */
KeyResult EditText::Key(int32_t ch, int32_t mods)
{
    HandleKey(ch, mods);
    return KeyResult::Hit;
}

/* handles a key in the field: arrows, Shift to extend the selection, Backspace and Delete, typing over the
   selection; typing stops at kMaxLength bytes, even over a selection */
// FUNCTION: EVNOVA 0x004d0640
void EditText::HandleKey(int32_t key, int32_t mods)
{
    int32_t &selStart = minValue;
    int32_t &selEnd = maxValue;
    std::string edited = hasText ? text : "";
    int32_t length = (int32_t)edited.size();
    int32_t from = std::clamp(selStart, 0, length);
    int32_t to = std::clamp(selEnd, from, length);
    bool extend = (mods & shiftKey) != 0;
    auto eraseSelection = [&]() {
        edited.erase(from, to - from);
        selEnd = selStart;
    };

    switch (key) {
    case kUpArrowChar:
        selStart = 0;
        if (!extend)
            selEnd = selStart;
        break;
    case kLeftArrowChar:
        if (selStart > 0)
            selStart -= 1;
        if (!extend)
            selEnd = selStart;
        break;
    case kDownArrowChar:
        selEnd = length;
        if (!extend)
            selStart = selEnd;
        break;
    case kRightArrowChar:
        if (selEnd < length)
            selEnd += 1;
        if (!extend)
            selStart = selEnd;
        break;
    case kBackspaceChar:
        if (selEnd != selStart) {
            eraseSelection();
            SetControlTextKeepSelection(this, edited.c_str());
        } else if (selStart > 0) {
            if (selStart > length)
                selStart = length;
            if (selStart > 0) {
                edited.erase(selStart - 1, 1);
                SetControlTextKeepSelection(this, edited.c_str());
                selStart -= 1;
            }
            selEnd = selStart;
        }
        break;
    case kDeleteChar:
        if (selEnd != selStart) {
            eraseSelection();
            SetControlTextKeepSelection(this, edited.c_str());
        } else if (selStart < length) {
            if (selStart < 0)
                selStart = 0;
            edited.erase(selStart, 1);
            SetControlTextKeepSelection(this, edited.c_str());
            selEnd = selStart;
        }
        break;
    default:
        if (!isprint(key))
            break;
        if ((size_t)length >= kMaxLength)
            break;
        if (selEnd != selStart)
            eraseSelection();
        edited.insert(edited.begin() + std::clamp<int32_t>(selStart, 0, (int32_t)edited.size()), (char)key);
        SetControlTextKeepSelection(this, edited.c_str());
        selStart += 1;
        selEnd = selStart;
        break;
    }
}

Rect PopUp::MenuPart() const
{
    Rect menu = box;
    menu.left += kPopUpTitleWidth;
    return menu;
}

/* the menu from the pop-up part; a choice sets the value, none is no hit */
bool PopUp::Track(Point, bool)
{
    int32_t chosen = SelectFromMenu();
    bool hit = chosen != 0;

    if (hit)
        value = chosen;
    owner->needsUpdate = 1;
    return hit;
}

KeyResult PopUp::Key(int32_t ch, int32_t)
{
    if (ch == ' ')
        return KeyResult::Redraw;
    if (ch == kUpArrowChar && value > 1) {
        value -= 1;
        return KeyResult::Redraw;
    }
    if (ch == kDownArrowChar && value < (int32_t)entries.size()) {
        value += 1;
        return KeyResult::Redraw;
    }
    return KeyResult::Ignored;
}

/* holds the menu open until the button is released; with no entries nothing is drawn or chosen, but the button is
   still waited for */
int32_t PopUp::SelectFromMenu()
{
    DialogPtr dlg = owner;
    int32_t count = (int32_t)entries.size();
    int32_t menuHeight = count * kPopUpRowHeight;
    int32_t result = 0;
    int32_t scroll = 0;
    int32_t maxScroll = 0;
    Rect menu = MenuPart();
    Point pt;

    GetGlobalMouse(&pt);
    if (!PtInRect(pt.h - dlg->bounds.left, pt.v - dlg->bounds.top, &menu))
        return 0;
    Rect *portRect = GetCWindowPortRect(gWind);
    GWorldContainer gw;
    /* as wide as the widest entry, measured in a new world's font */
    CreateGWorldContainer(&gw, 0, &menu);
    if (gw.world != nullptr) {
        SetGWorldContainer(&gw);
        for (const std::string &entry : entries) {
            int32_t width = MeasureCString(entry.c_str()) + kPopUpEntryMargin;
            if (width > menu.right - menu.left + kPopUpMenuWidthPad)
                menu.right = menu.left + width + kPopUpMenuWidthPad;
        }
        UnsetGWorldContainer(&gw);
        DisposeGWorldContainer(&gw);
    }
    /* an even width */
    if ((menu.right - menu.left) % 2 != 0)
        menu.right += 1;
    menu.bottom = menu.top + menuHeight;
    OffsetRect(&menu, dlg->bounds.left, dlg->bounds.top);
    /* kept on the screen; one taller than the screen fills it and scrolls */
    if (menuHeight > portRect->bottom - portRect->top) {
        menu.top = portRect->top;
        menu.bottom = portRect->bottom;
        maxScroll = menuHeight - (portRect->bottom - portRect->top);
    } else if (menu.bottom > portRect->bottom) {
        OffsetRect(&menu, 0, portRect->bottom - menu.bottom);
    } else if (menu.top < portRect->top) {
        OffsetRect(&menu, 0, portRect->top - menu.top);
    }
    CreateGWorldContainer(&gw, 0, &menu);
    if (gw.world != nullptr) {
        UI::ScaleUIPort(gw.world);
        if (count > 0)
            UI::Canvas::MakeNewTarget(gw.world);
    }
    short lastH = -1;
    short lastV = -1;
    do {
        GetGlobalMouse(&pt);
        if (maxScroll != 0 && scroll > 0 && pt.v < kPopUpRowHeight) {
            scroll -= kPopUpRowHeight;
            if (scroll < 0)
                scroll = 0;
            lastH = lastV = -1;
        } else if (maxScroll != 0 && scroll < maxScroll &&
                   pt.v > portRect->bottom - portRect->top - kPopUpRowHeight) {
            scroll += kPopUpRowHeight;
            if (scroll > maxScroll)
                scroll = maxScroll;
            lastH = lastV = -1;
        }
        if (pt.h != lastH || pt.v != lastV) {
            if (gw.world != nullptr && PtInRect(pt.h, pt.v, &menu))
                result = (pt.v - (menu.top - scroll)) / kPopUpRowHeight + 1;
            else
                result = 0;
            if (gw.world != nullptr && count > 0) {
                /* the menu's painter ends before the copy reads its target */
                {
                    UI::Painter painter{ UI::Surface(gw) };
                    DrawPopUpMenu(painter, dlg->items->colours, entries, menu, scroll, result);
                }
                UI::Painter(UI::Surface::Screen()).Copy(UI::Surface(gw), menu, menu);
            }
            ScreenEndScene();
            lastV = pt.v;
            lastH = pt.h;
        }
        HandleIntroMusic(0);
        Screen::Idle();
        KeyboardKbhit();
    } while (MouseReadButtons() != 0);
    DisposeGWorldContainer(&gw);
    dlg->needsUpdate = 1;
    RedrawDialogs(1);
    ScreenEndScene();
    return result;
}

void PushButton::Draw(UI::Painter &p) const
{
    const DialogColours &colours = Colours(*this);
    const RGBColor &title = value != 0 ? colours.pressedInk : colours.ink;
    UI::TextSpec spec = ItemText(title);

    if (value != 0)
        DrawBevel(p, box, &colours.pressed, colours.dark, colours.light);
    else
        DrawBevel(p, box, &colours.face, colours.light, colours.dark);
    p.Frame(box, colours.ink);
    if (hasText) {
        short width = p.Measure(text, spec);
        short v = CapsCenteredPenV(box.top, box.bottom);
        p.Text((short)((box.right + box.left) / 2 - width / 2), v, text, spec);
        if (itemNo == owner->editItem)
            DrawFocusInside(p, box, title);
    }
}

void CheckBox::Draw(UI::Painter &p) const
{
    const DialogColours &colours = Colours(*this);
    UI::TextSpec spec = ItemText(colours.ink);
    Rect bevel;

    SetRect(&bevel, box.left, box.top, box.left + kCheckBoxSize, box.top + kCheckBoxSize);
    if (value != 0) {
        DrawBevel(p, bevel, &colours.face, colours.dark, colours.light);
        p.Line(bevel.left + kCheckMarkInset, bevel.top + kCheckMarkInset, bevel.right - kCheckMarkInset,
               bevel.bottom - kCheckMarkInset, colours.paper);
        p.Line(bevel.right - kCheckMarkInset, bevel.top + kCheckMarkInset, bevel.left + kCheckMarkInset,
               bevel.bottom - kCheckMarkInset, colours.paper);
    } else {
        DrawBevel(p, bevel, &colours.face, colours.light, colours.dark);
    }
    p.Frame(bevel, colours.ink);
    if (hasText) {
        short x = bevel.left + kCheckBoxLabelX;
        short y = (box.top + box.bottom) / 2 + kCheckBoxBaselineDrop;
        p.Text(x, y, text, spec);
        if (itemNo == owner->editItem) {
            p.SetFont(spec);
            DrawDottedFrame(p, MeasureTextBox(text, x, y), colours.ink);
        }
    }
}

void StaticText::Draw(UI::Painter &p) const
{
    const DialogColours &colours = Colours(*this);

    if (hasText) {
        p.TextBox(box, text, ItemText(colours.ink), colours.paper);
        if (itemNo == owner->editItem)
            DrawDottedFrame(p, box, colours.ink);
    }
}

void EditText::Draw(UI::Painter &p) const
{
    const DialogColours &colours = Colours(*this);
    Rect bevel = box;

    InsetRect(&bevel, -1, -1);
    DrawBevel(p, bevel, &colours.paper, colours.light, colours.paper);
    p.Frame(box, colours.ink);
    if (hasText) {
        Rect inner;
        SetRect(&inner, box.left + kEditTextInset, box.top + kEditTextInset, box.right - kEditTextInset, box.bottom);
        p.Text(box.left + kEditTextInset, box.bottom - kEditTextInset, text, ItemText(colours.ink), inner);
    }
    if (owner->editItem == itemNo) {
        p.SetFont(ItemText(colours.ink));
        if (minValue < maxValue)
            DrawSelection(p);
        else if (gCaretPhase != 0)
            DrawCaret(p);
    }
}

/* the selection in device pixels, from the measured device advances; its text again in the pressed ink */
void EditText::DrawSelection(UI::Painter &p) const
{
    const DialogColours &colours = Colours(*this);
    UI::Mapping map(CurrentGrafPort->pix);
    Rect selection;

    selection.top = (short)map.Y(box.top + kEditSelectionInset);
    selection.left = (short)map.X(box.left + kEditSelectionInset);
    selection.bottom = (short)map.Y(box.bottom - kEditSelectionInset);
    selection.right = (short)map.X(box.right - kEditSelectionInset);
    if ((size_t)maxValue < text.size()) {
        int32_t rightBound = selection.left + TextDeviceWidth(text.c_str(), maxValue);
        if (selection.right > rightBound)
            selection.right = (short)rightBound;
    }
    selection.left += TextDeviceWidth(text.c_str(), minValue);
    p.FillDevice(selection, colours.ink);
    if (hasText) {
        Rect inner;
        SetRect(&inner, box.left + kEditTextInset, box.top + kEditTextInset, box.right - kEditTextInset, box.bottom);
        p.Text(box.left + kEditTextInset, box.bottom - kEditTextInset, text, ItemText(colours.pressedInk), inner,
               &selection);
    }
}

/* the caret: a pen-wide line in device pixels, one logical pixel left of the next glyph */
void EditText::DrawCaret(UI::Painter &p) const
{
    const DialogColours &colours = Colours(*this);
    UI::Mapping map(CurrentGrafPort->pix);
    Rect caret;

    caret.left = (short)(map.X(box.left + kEditCaretInset) + TextDeviceWidth(text.c_str(), minValue));
    caret.right = (short)(caret.left + map.X(box.left + kEditCaretInset + CurrentGrafPort->pnSize.h)
                          - map.X(box.left + kEditCaretInset));
    caret.top = (short)map.Y(box.top + kEditTextInset);
    caret.bottom = (short)map.Y(box.bottom - kEditCaretBottom + CurrentGrafPort->pnSize.v);
    if (caret.left < map.X(box.right - kEditTextInset))
        p.FillDevice(caret, colours.ink);
}

/* the text the closed pop-up shows */
const char *PopUp::ShownText() const
{
    int32_t count = (int32_t)entries.size();

    if (count <= 0)
        return text.c_str();
    if (value >= 1 && value <= count)
        return entries[value - 1].c_str();
    if (value == 0)        // BUG (all versions): the title is read from its 4th byte; no API call leaves a pop-up at 0
        return text.size() > 3 ? text.c_str() + 3 : "";
    return "";
}

void PopUp::Draw(UI::Painter &p) const
{
    const DialogColours &colours = Colours(*this);
    UI::TextSpec spec = ItemText(colours.ink);
    Rect titleBox = box;

    titleBox.left += kPopUpTitleInset;
    titleBox.right = MenuPart().left;
    p.Fill(titleBox, colours.paper);
    p.SetFont(spec);
    p.Text(titleBox.left, titleBox.top + PopUpRowBaseline(CurrentGrafPort->txSize), text, spec);
    if (!ShowsAllRows())
        DrawClosed(p);
    else
        DrawAllRows(p);
}

/* the menu part as a bevel with the chosen entry and the focus frame */
void PopUp::DrawClosed(UI::Painter &p) const
{
    const DialogColours &colours = Colours(*this);
    UI::TextSpec spec = ItemText(colours.ink);
    Rect menuPart = MenuPart();
    const char *shown = ShownText();

    DrawBevel(p, menuPart, &colours.face, colours.light, colours.dark);
    short width = p.Measure(shown, spec) + kPopUpEntryMargin;
    p.Text(menuPart.right - width, menuPart.top + PopUpRowBaseline(CurrentGrafPort->txSize), shown, spec);
    if (owner->editItem == itemNo)
        DrawFocusInside(p, menuPart, colours.ink);
}

/* every entry in rows below the title, the chosen one highlighted */
void PopUp::DrawAllRows(UI::Painter &p) const
{
    const DialogColours &colours = Colours(*this);
    UI::TextSpec spec = ItemText(colours.ink);
    Rect menuPart = MenuPart();
    int32_t count = (int32_t)entries.size();
    short baseline = PopUpRowBaseline(CurrentGrafPort->txSize);

    menuPart.bottom = menuPart.top + (count * kPopUpRowHeight);
    p.Fill(menuPart, colours.paper);
    DrawBevel(p, menuPart, &colours.face, colours.light, colours.dark);
    for (int32_t row = 0; row < count; row++) {
        short rowTop = menuPart.top + row * kPopUpRowHeight;
        short width = p.Measure(entries[row], spec) + kPopUpEntryMargin;
        p.Text(menuPart.right - width, rowTop + baseline, entries[row], spec);
        if (row == value - 1) {
            Rect hilite = PopUpRowHilite(menuPart, rowTop);
            Rect deviceHilite = UI::Mapping(CurrentGrafPort->pix).DeviceRect(hilite);
            p.Fill(hilite, colours.hilite);
            p.Text(menuPart.right - width, rowTop + baseline, entries[row], ItemText(colours.pressedInk), menuPart,
                   &deviceHilite);
        }
    }
}

void PictureItem::Draw(UI::Painter &p) const
{
    p.Picture(pic, box);
}

void IconItem::Draw(UI::Painter &p) const
{
    p.Icon(icon, box, UI::IconFit::Stretch);
}

}
