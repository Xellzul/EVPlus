/* dialog.h -- a modal dialog and the PICTs it draws, both released when they go out of scope; the start and the
   copy of an update proc; the items of a dialog built in code */
#pragma once
#include <initializer_list>
#include "dialoglayout.h"

namespace UI {
class Painter;
}

/* A PICT kept in the global an update proc draws from; released and cleared when destroyed. */
class Picture {
public:
    Picture() = default;
    explicit Picture(PicHandle &slot) : slot(&slot) {}
    ~Picture() { Release(); }
    Picture(const Picture &) = delete;
    Picture &operator=(const Picture &) = delete;

    void Bind(PicHandle &to) { slot = &to; }
    PicHandle Load(short id) { return *slot = GetPicture(id); }
    void Release();

private:
    PicHandle *slot = nullptr;
};

/* The start of an update proc: the dialog's area of the load page black, then the backdrop (if any) over it. */
void BeginDialogPage(UI::Painter &p, DialogPtr dlg, PicHandle backdrop);

/* The end of an update proc: what was drawn on the load page copied onto the dialog (whole port or one box). */
void LoadPageToDialog(DialogPtr dlg);
void LoadPageToDialog(DialogPtr dlg, const Rect &box);

/* the size and items of a dialog built in code, numbered from 1 as they are added */
class ItemList {
public:
    ItemList(short width, short height)
    {
        list.width = width;
        list.height = height;
    }

    /* text kept only for the text kinds (NULL: empty), resID only for the resource kinds */
    short add(ItemKind kind, short top, short left, short bottom, short right, const char *text = nullptr,
              short resID = 0)
    {
        LayoutItem item;
        item.kind = kind;
        item.box = Geom::Rect{ left, top, right, bottom };
        if (IsTextKind(kind))
            item.text = text != nullptr ? text : "";
        else if (IsResourceKind(kind))
            item.resID = resID;
        list.items.push_back(item);
        return size();
    }
    const DialogLayout &layout() const { return list; }
    short size() const { return static_cast<short>(list.items.size()); }

private:
    DialogLayout list;
};

/* A dialog from its DLOG/DITL (or an item list). Open sets `global` if given; Close disposes the dialog once
   and clears it. Dialogs are a stack: close them in reverse order of opening. Any idle may run the update proc
   while the dialog is open, so what it draws from (pictures, edit records, lists) is freed after Close. */
class Dialog {
public:
    Dialog() = default;
    ~Dialog() { Close(); }
    Dialog(const Dialog &) = delete;
    Dialog &operator=(const Dialog &) = delete;

    DialogPtr Open(short dlogID, DialogUpdateProc update = nullptr, DialogEventProc filter = nullptr,
                   DialogPtr *to = nullptr);
    DialogPtr Open(const ItemList &items, DialogUpdateProc update, DialogEventProc filter, DialogPtr *to = nullptr);
    void Close();

    bool IsOpen() const { return dlg != nullptr; }
    short Modal();                  /* the item hit */
    short ModalUntil(std::initializer_list<short> items);  /* Modal until one of items is hit; that item */
    void GuardInput();              /* input ignored for the player's Dialog Delay (GuardDialogInput) */

private:
    DialogPtr Opened(DialogPtr opened, DialogPtr *to);

    DialogPtr dlg = nullptr;
    DialogPtr *global = nullptr;
};
