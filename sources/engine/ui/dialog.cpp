/* dialog.cpp -- Dialog, Picture, BeginDialogPage and LoadPageToDialog */
#include "dialog.h"
#include "painter.h"
#include "player.h"

void Picture::Release()
{
    if (slot != nullptr && *slot != NULL) {
        QDReleaseResource(*slot);
        *slot = NULL;
    }
}

void BeginDialogPage(UI::Painter &p, DialogPtr dlg, PicHandle backdrop)
{
    p.Fill(DialogPortBox(dlg), UI::kBlack);
    if (backdrop != NULL)
        p.Picture(backdrop, DialogPortBox(dlg));
}

void LoadPageToDialog(DialogPtr dlg)
{
    LoadPageToDialog(dlg, DialogPortBox(dlg));
}

void LoadPageToDialog(DialogPtr dlg, const Rect &box)
{
    UI::Painter p(UI::Surface::Dialog(dlg));

    p.Copy(UI::Surface::Load(), box, box);
}

DialogPtr Dialog::Opened(DialogPtr opened, DialogPtr *to)
{
    dlg = opened;
    global = to;
    if (global != nullptr)
        *global = dlg;
    return dlg;
}

DialogPtr Dialog::Open(short dlogID, DialogUpdateProc update, DialogEventProc filter, DialogPtr *to)
{
    return Opened(GetNewDialog(dlogID, update, filter), to);
}

DialogPtr Dialog::Open(const ItemList &items, DialogUpdateProc update, DialogEventProc filter, DialogPtr *to)
{
    return Opened(NewDialogFromLayout(items.layout(), update, filter), to);
}

void Dialog::Close()
{
    if (dlg == nullptr)
        return;
    DisposeDialog(dlg);
    dlg = nullptr;
    if (global != nullptr)
        *global = NULL;
}

void Dialog::GuardInput()
{
    GuardDialogInput(dlg, settings.dialogDelay);
}

short Dialog::Modal()
{
    short hit = 0;

    ModalDialog(&hit);
    return hit;
}

/* gQuit is not checked: no caller ends on it */
short Dialog::ModalUntil(std::initializer_list<short> items)
{
    while (true) {
        short hit = Modal();
        for (short item : items) {
            if (hit == item)
                return hit;
        }
    }
}
