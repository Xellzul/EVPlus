/* newpilotdlg.cpp -- the New Pilot confirm/abort gate (win 0x0048a7e0). Notes: Research/notes/newpilotdlg.md */

#include "dialogs.h"
#include "game.h"
#include "gameutil.h"
#include "dialog.h"
#include "text.h"

#define kNewPilotDlogID          0xc1d
#define kNewPilotOneCharDlogID   0xc1e
#define kItemOK                      1
#define kItemCancel                  2
#define kItemStrictPlay              4
#define kItemFirstNameField          8
#define kItemGenderPopup            11
#define kItemCharPopup              13
#define kNameFieldCount              2
#define kNameFieldStride         0x100
#define kMaxPilotNameLen          0x18
#define kSelectAllNameText        0xfe

/* The pilot's name names its file: the name field takes no ':', '/' or '\'. */
static Boolean NameFieldFilter(DialogPtr dlg, const DialogEvent &ev, short *itemHit)
{
    uint32_t c;

    if (ev.what != DialogInput::Key || dlg->editItem != kItemFirstNameField)
        return 0;
    if (ev.press.kind == PressKind::Text)
        c = ev.press.text;
    else
        c = ev.press.typed ? ev.press.ch : 0;
    return c == ':' || c == '/' || c == '\\';
}


// FUNCTION: EVNOVA 0x0048a7e0
// MAC: _DoNewPilotNameDialog i386 0x000165cc ppc 0x0001a3ec
Boolean DoNewPilotNameDialog(char *strictPlay)
{
    short resID;
    uint32_t resType;
    int32_t selected;
    int32_t idx;
    short itemHit;
    Boolean result;
    Boolean done;
    Rect box;
    short type;
    Boolean strict;
    short n;
    Str255 savedName;
    Str255 rawDefaultName;
    void *h;
    ControlPtr ctl;
    Dialog dialog;
    DialogPtr dlg;
    unsigned char *p;
    short i;
    Handle res;
    short count;

    done = 0;
    strict = *strictPlay;
    n = CountResources(kCharType);
    if (n > 1) {
        count = 0;
        for (i = 0; i < n; i++) {
            res = GetIndResource(kCharType, (i + 1));
            if (res != NULL) {
                Str255 resName;
                resName[0] = 0;
                GetResInfo(res, &resID, &resType, resName);
                if (IsListedResourceName(resName))
                    count++;
                ReleaseResource(res);
            }
        }
    } else {
        count = 0;
    }
    dlg = dialog.Open(count > 1 ? kNewPilotDlogID : kNewPilotOneCharDlogID, nullptr, NameFieldFilter);
    if (!dialog.IsOpen())
        return 0;

    SetDialogDefaultItem(dlg, 1);
    FrontWindow(dlg);
    DrawDialog(dlg);

    GetDialogItem(dlg, kItemStrictPlay, &type, (Handle *)&h, &box);
    ctl = (ControlPtr)h;
    if (strict != 0)
        SetControlValue(ctl, 1);
    else
        SetControlValue(ctl, 0);

    for (i = 0, p = newPlayerName[0]; i < kNameFieldCount; i++) {
        GetDialogItem(dlg, i + kItemFirstNameField, &type, (Handle *)&h, &box);
        SetDialogItemText((Handle)h, p);
        p += kNameFieldStride;
    }
    SelectDialogItemText(dlg, kItemFirstNameField, 0, kSelectAllNameText);
    FlushEvents(everyEvent - diskMask, 0);

    /* the pop-up starts on the default character */
    GetDefaultCharResourceName(rawDefaultName);
    std::string defaultName = FromPascalToNul(rawDefaultName);
    GetDialogItem(dlg, kItemCharPopup, &type, (Handle *)&h, &box);
    ctl = (ControlPtr)h;
    selected = 1;
    if (!defaultName.empty()) {
        for (idx = 1; idx <= CountMenuItems(ctl); idx++) {
            char entry[256];
            GetMenuItemCText(ctl, idx, entry);
            if (defaultName == entry) {
                selected = idx;
                break;
            }
        }
    }
    SetControlValue(ctl, selected);

    do {
        itemHit = dialog.Modal();
        if (itemHit == kItemOK) {
            result = 1;
            done = 1;
            for (n = 0; n < kNameFieldCount; n++) {
                GetDialogItem(dlg, n + kItemFirstNameField, &type, (Handle *)&h, &box);
                GetDialogItemText((Handle)h, savedName);
                PtoCstr(savedName);
                if (strlen((char *)savedName) > kMaxPilotNameLen
                        || (n == 0 && strpbrk((char *)savedName, ":/\\") != NULL)) {
                    SysBeep(0);
                    result = 0;
                    done = 0;
                    SelectDialogItemText(dlg, n + kItemFirstNameField, 0,
                                         kMaxPilotNameLen - 1);
                    break;
                }
            }
        }
        if (itemHit == kItemStrictPlay) {
            if (strict != 0)
                strict = 0;
            else
                strict = 1;
            GetDialogItem(dlg, kItemStrictPlay, &type, (Handle *)&h, &box);
            ctl = (ControlPtr)h;
            if (strict != 0)
                SetControlValue(ctl, 1);
            else
                SetControlValue(ctl, 0);
        }
        if (itemHit == kItemCancel) {
            result = 0;
            done = 1;
        }
    } while (done == 0);

    if (result != 0) {
        for (i = 0, p = newPlayerName[0]; i < kNameFieldCount; i++) {
            GetDialogItem(dlg, i + kItemFirstNameField, &type, (Handle *)&h, &box);
            GetDialogItemText((Handle)h, p);
            p += kNameFieldStride;
        }
        *strictPlay = strict;
        GetDialogItem(dlg, kItemCharPopup, NULL, (Handle *)&ctl, NULL);
        GetMenuItemText(ctl, GetControlValue(ctl), newPilotPopupChoice[0]);
        GetDialogItem(dlg, kItemGenderPopup, NULL, (Handle *)&ctl, NULL);
        GetMenuItemText(ctl, GetControlValue(ctl), newPilotPopupChoice[1]);
    }
    dialog.Close();
    return result;
}
