/* alerts.cpp -- alerts, yes/no, text input and quantity dialogs */

#include "dialogs.h"
#include "render.h"
#include "ai.h"
#include "dialog.h"
#include "platform.h"
#include "text.h"

DialogPtr alertDialog;
DialogPtr qtyDialog;

/* the port's body takes no arguments and answers the single window; every
   caller still passes the dialog, so it is declared that way here */

// FUNCTION: EVNOVA 0x004976b0
// MAC: _EVNoteAlert i386 0x00055710 ppc 0x0005d994
void EVNoteAlert(const unsigned char *text)
{
    Boolean done;
    short itemHit;

    done = 0;
    Dialog dialog;
    dialog.Open(3000, NULL, NULL, &alertDialog);
    if (!dialog.IsOpen()) {
        char message[256];

        memcpy(message, text + 1, text[0]);
        message[text[0]] = 0;
        PlatAlert("EV Nova", message);
        return;
    }
    SetDialogDefaultItem(alertDialog, 1);
    DrawDialog(alertDialog);
    SetItemText(alertDialog, 3, FromPascal(text));
    FlushEvents(everyEvent - diskMask, 0);
    ShowTheCursor();
    do {
        itemHit = dialog.Modal();
        if (itemHit == 1)
            done = 1;
    } while (done == 0);
    dialog.Close();
}

// FUNCTION: EVNOVA 0x004977d0
// MAC: _EVYesNoDialog i386 0x0005558c ppc 0x0005d84c
Boolean EVYesNoDialog(unsigned char *text)
{
    Boolean done;
    Boolean result;
    short itemHit;

    done = 0;
    Dialog dialog;
    dialog.Open(3002, NULL, NULL, &alertDialog);
    if (!dialog.IsOpen())
        return 0;
    SetDialogDefaultItem(alertDialog, 1);
    SetItemText(alertDialog, 3, FromPascal(text));
    FlushEvents(everyEvent - diskMask, 0);
    ShowTheCursor();
    do {
        itemHit = dialog.Modal();
        if (itemHit == 1) {
            result = 1;
            done = 1;
        }
        if (itemHit == 5) {
            result = 0;
            done = 1;
        }
    } while (done == 0);
    dialog.Close();
    return result;
}

// FUNCTION: EVNOVA 0x00497900
// MAC: _EVTextInputDialog i386 0x000552a3 ppc 0x0005d610
Boolean EVTextInputDialog(const unsigned char *prompt, const unsigned char *initial, short maxLen)
{
    Boolean result;
    Boolean done;
    Str255 text;
    short itemHit;

    done = 0;
    Dialog dialog;
    dialog.Open(3001, NULL, NULL, &alertDialog);
    if (!dialog.IsOpen())
        return 0;
    SetDialogDefaultItem(alertDialog, 1);
    SetItemText(alertDialog, 3, FromPascal(prompt));
    SetItemText(alertDialog, 5, FromPascal(initial));
    SelectDialogItemText(alertDialog, 5, 0, 254);
    FlushEvents(everyEvent - diskMask, 0);
    ShowTheCursor();
    do {
        itemHit = dialog.Modal();
        if (itemHit == 1) {
            ToStr255(ItemText(alertDialog, 5), text);
            if (text[0] <= maxLen) {
                result = 1;
                done = 1;
            } else {
                SysBeep(0);
                SelectDialogItemText(alertDialog, 5, 0, maxLen - 1);
            }
        }
        if (itemHit == 6) {
            result = 0;
            done = 1;
        }
    } while (done == 0);
    ToStr255(ItemText(alertDialog, 5), textInputString);
    dialog.Close();
    return result;
}

#define kQtyDlogID 0x3eb
#define kQtyPromptItem 1
#define kQtyMaxItem 2
#define kQtyTextItem 3

// FUNCTION: EVNOVA 0x0049e8e0
// MAC: _DoQuantityDialog i386 0x00056d5b ppc 0x0005f1e4
int32_t DoQuantityDialog(int32_t maxCount, short mode)
{
    short itemHit;
    int32_t value;
    Boolean done;
    short i;
    Str255 text;
    Str255 digits;
    Boolean allDigits;
    short destIdx;
    int32_t result;
    Dialog dialog;

    dialog.Open(kQtyDlogID, NULL, NULL, &qtyDialog);
    if (!dialog.IsOpen())
        return 0;

    SelectDialogItemText(qtyDialog, kQtyTextItem, 0, 0x7fff);

    if (mode == 1)
        SetButtonTitle(qtyDialog, kQtyPromptItem, FromPascal(buttonLabel[kSellButtonLabel]));
    else if (mode == 2)
        SetButtonTitle(qtyDialog, kQtyPromptItem, FromPascal(buttonLabel[kBetButtonLabel]));
    else
        SetButtonTitle(qtyDialog, kQtyPromptItem, FromPascal(buttonLabel[kBuyButtonLabel]));
    if (mode == 2)
        GetIndString(text, kGameStrList, 0x174);
    else
        GetIndString(text, kGameStrList, 0x173);

    SetItemText(qtyDialog, kQtyMaxItem, FromPascal(text));

    NumToString(maxCount, text);
    SetItemText(qtyDialog, kQtyTextItem, FromPascal(text));

    done = 0;
    result = 0;
    do {
        itemHit = dialog.Modal();
        if (itemHit == 4) {
            done = 1;
        } else if (itemHit == 1) {
            ToStr255(ItemText(qtyDialog, kQtyTextItem), text);
            if (text[0] != 0) {
                allDigits = 1;
                digits[0] = 0;
                destIdx = 1;
                for (i = 0; i < text[0]; i++) {
                    if (text[i + 1] >= '0' && text[i + 1] <= '9') {
                        digits[0]++;
                        digits[destIdx] = text[i + 1];
                        destIdx++;
                    } else {
                        allDigits = 0;
                    }
                }
                if (allDigits) {
                    StringToNum(text, &value);
                    if (value >= 0 && value <= maxCount) {
                        result = value;
                        done = 1;
                    } else {
                        SysBeep(0);
                        if (value < 0)
                            NumToString(0, text);
                        else
                            NumToString(maxCount, text);
                        SetItemText(qtyDialog, kQtyTextItem, FromPascal(text));
                        SelectDialogItemText(qtyDialog, kQtyTextItem, 0, 0x7fff);
                    }
                } else {
                    SysBeep(0);
                    SetItemText(qtyDialog, kQtyTextItem, FromPascal(digits));
                    SelectDialogItemText(qtyDialog, kQtyTextItem, 0, 0x7fff);
                }
            } else {
                SysBeep(0);
                SetItemText(qtyDialog, kQtyTextItem, "");
                SelectDialogItemText(qtyDialog, kQtyTextItem, 0, 0x7fff);
            }
        }
    } while (!done);

    dialog.Close();
    return result;
}
