/* dialogitems.h -- a dialog's items: one class per kind, owned by the dialog's DialogItems */
#pragma once
#include <memory>
#include <string>
#include <vector>
#include "macport.h"
#include "dialoglayout.h"

namespace UI { class Painter; }

/* the item kinds the dialog manager tests as built: a DITL radio is built as a check box, a loaded control as a
   pop-up */
constexpr int32_t kButtonItem = static_cast<int32_t>(ItemKind::Button);
constexpr int32_t kCheckBoxItem = static_cast<int32_t>(ItemKind::CheckBox);
constexpr int32_t kRadioButtonItem = static_cast<int32_t>(ItemKind::Radio);
constexpr int32_t kEditTextItem = static_cast<int32_t>(ItemKind::EditText);
constexpr int32_t kIconItem = static_cast<int32_t>(ItemKind::Icon);
constexpr int32_t kPictureItem = static_cast<int32_t>(ItemKind::Picture);
constexpr int32_t kPopUpItem = 0x80;        /* a loaded control; not a DITL kind */

/* the bytes a Str255 holds */
constexpr size_t kStr255Max = 255;

/* what a focused item made of a key */
enum class KeyResult : unsigned char { Ignored, Redraw, Hit };

/* a dialog item, numbered from 1; GetDialogItem's Handle points at one */
struct ControlRecord {
    int32_t kind = 0;           /* as built */
    int32_t itemNo = 0;
    int32_t value = 0;          /* button: held; check box: on; pop-up: entry from 1; icon, picture, control: its id */
    int32_t minValue = 0;       /* edit text: the selection's start; pop-up: 0 shows one row; others: range minimum */
    int32_t maxValue = 0;       /* edit text: the selection's end; others: range maximum */
    Rect box = {};
    DialogPtr owner = nullptr;
    Boolean enabled = 1;        /* the item is drawn only while nonzero */
    std::string text;           /* text items', user items' and unloaded controls' text; a pop-up's title */
    bool hasText = false;       /* true once text has been set; SetControlText(NULL) clears it */

    ControlRecord() = default;
    ControlRecord(const ControlRecord &) = delete;
    ControlRecord &operator=(const ControlRecord &) = delete;
    virtual ~ControlRecord() = default;

    /* true when the text accessors return the text */
    bool ShowsText() const { return hasText && HoldsText(); }

    /* defaults: drawn as nothing, focusable, a click is a hit, Space redraws */
    virtual void Draw(UI::Painter &) const {}                          /* on the dialog, through its Painter */
    virtual bool Focusable() const { return true; }                     /* click, Tab and first focus */
    virtual bool HoldsText() const { return true; }                     /* the text accessors read it */
    virtual bool Track(Point, bool) { return true; }                    /* a click at a global point; false: no hit */
    virtual KeyResult Key(int32_t ch, int32_t) { return ch == ' ' ? KeyResult::Redraw : KeyResult::Ignored; }
};

namespace DialogItem {

/* button (DITL kind 4) */
class PushButton final : public ControlRecord {
public:
    void Draw(UI::Painter &p) const override;
    bool Track(Point where, bool) override;
    KeyResult Key(int32_t ch, int32_t) override;
};

/* check box (5); a DITL radio (6) is built as one too */
class CheckBox final : public ControlRecord {
public:
    void Draw(UI::Painter &p) const override;
    bool Track(Point where, bool) override;
    KeyResult Key(int32_t ch, int32_t) override;
};

/* static text (8) */
class StaticText final : public ControlRecord {
public:
    void Draw(UI::Painter &p) const override;
    bool Focusable() const override { return false; }
};

/* edit text (0x10); typing stops at kMaxLength bytes */
class EditText final : public ControlRecord {
public:
    static constexpr size_t kMaxLength = kStr255Max;

    void Draw(UI::Painter &p) const override;
    bool Track(Point where, bool doubleClick) override;
    KeyResult Key(int32_t ch, int32_t mods) override;

private:
    void HandleKey(int32_t key, int32_t mods);
    void DrawSelection(UI::Painter &p) const;
    void DrawCaret(UI::Painter &p) const;
};

/* pop-up (0x80), from a CNTL with procID 1008 or 1012 */
class PopUp final : public ControlRecord {
public:
    std::vector<std::string> entries;

    bool ShowsAllRows() const { return minValue != 0; }
    Rect MenuPart() const;                      /* the box right of the title */

    void Draw(UI::Painter &p) const override;
    bool Track(Point, bool) override;
    KeyResult Key(int32_t ch, int32_t) override;
    int32_t SelectFromMenu();                   /* the entry released on, from 1, or 0 */

private:
    const char *ShownText() const;
    void DrawClosed(UI::Painter &p) const;
    void DrawAllRows(UI::Painter &p) const;
};

/* picture (0x40); the PICT is released with the item */
class PictureItem final : public ControlRecord {
public:
    PicHandle pic = nullptr;
    ~PictureItem() override;
    void Draw(UI::Painter &p) const override;
    bool Focusable() const override { return false; }
    bool HoldsText() const override { return false; }
};

/* icon (0x20); the cicn is disposed with the item */
class IconItem final : public ControlRecord {
public:
    CIconHandle icon = nullptr;
    ~IconItem() override;
    void Draw(UI::Painter &p) const override;
    bool Focusable() const override { return false; }
    bool HoldsText() const override { return false; }
};

/* user item (0): draws nothing, not focusable */
class UserItem final : public ControlRecord {
public:
    bool Focusable() const override { return false; }
};

/* a control (7) that did not load: draws nothing, focusable */
class UnloadedControl final : public ControlRecord {};

}

/* the items a dialog owns, item n at [n - 1]; items never move while the dialog lives */
class DialogItems {
public:
    explicit DialogItems(const DialogColours &colours) : colours(colours) {}

    const DialogColours colours;
    ControlRecord *At(int32_t itemNo) const;        /* NULL outside 1..count */
    ControlRecord *Add(std::unique_ptr<ControlRecord> item);
    int32_t Count() const { return static_cast<int32_t>(items.size()); }

private:
    std::vector<std::unique_ptr<ControlRecord>> items;
};

/* makes the item an entry lays out and appends it to dlg; NULL for a kind that makes no item */
ControlRecord *MakeItem(DialogPtr dlg, const LayoutItem &entry);
/* sets the text, keeping the selection and the value */
void SetControlTextKeepSelection(ControlPtr ctl, const char *text);
