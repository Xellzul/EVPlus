/* dialoglayout.h -- a dialog's size and items as data, read from DLOG/DITL bytes or built in code */
#pragma once
#include <stddef.h>
#include <string>
#include <vector>
#include "engine/core/geometry.hpp"
#include "macport.h"

/* a DITL kind byte: the kind in the low bits, the disabled flag in the high bit */
constexpr unsigned char kItemKindMask = 0x7f;
constexpr unsigned char kItemDisabledBit = 0x80;

inline ItemKind KindFromByte(unsigned char kindByte)
{
    return static_cast<ItemKind>(kindByte & kItemKindMask);
}

/* button, check box, radio, static text and edit text: the kinds that carry text */
bool IsTextKind(ItemKind kind);
/* control, icon and picture: the kinds that carry a resource id */
bool IsResourceKind(ItemKind kind);

/* one item as laid out: what a DITL entry or a built-in list holds */
struct LayoutItem {
    ItemKind kind = ItemKind::User;
    bool disabled = false;      /* the DITL's high bit; read, not used */
    Geom::Rect box;
    std::string text;           /* button, check box, radio, static and edit text, to the first NUL */
    short resID = 0;            /* control (CNTL), icon (cicn), picture (PICT) */
    bool hasResID = true;       /* false: the entry's data holds no id, so nothing is loaded */
};

/* a grey from a 5-bit level, widened to 8 bits as a 16-bit pixel is */
constexpr RGBColor Grey5(unsigned level)
{
    return RGBColor::Grey((unsigned char)(level << 3 | level >> 2));
}

/* the 5-bit levels of the widgets' greys */
constexpr unsigned kMaxGreyLevel = 31;
constexpr unsigned kFaceLevel = 17;             /* the 16-bit grey 35000 */
constexpr unsigned kLightLevel = 24;            /* 50000 */
constexpr unsigned kPressedLevel = 12;          /* 25000 */
constexpr unsigned kDarkLevel = 7;              /* 15000 */

/* the built-in widgets' colours */
struct DialogColours {
    RGBColor face = Grey5(kFaceLevel);
    RGBColor light = Grey5(kLightLevel);
    RGBColor pressed = Grey5(kPressedLevel);
    RGBColor dark = Grey5(kDarkLevel);
    RGBColor hilite = Grey5(kMaxGreyLevel - kFaceLevel);     /* the face inverted */
    RGBColor paper = { 0xff, 0xff, 0xff };
    RGBColor ink = { 0, 0, 0 };
    RGBColor pressedInk = { 0xff, 0xff, 0xff };   /* a pressed button's title, a highlighted row's text */
};

/* a dialog's size, items (item 1 first) and colours */
struct DialogLayout {
    short width = 0;
    short height = 0;
    std::vector<LayoutItem> items;
    DialogColours colours;
};

/* a DLOG's size and DITL id from its big-endian bytes; false when too short */
bool ReadDlog(const unsigned char *dlog, size_t size, DialogLayout &layout, short &ditlID);
/* a DITL's items appended from its big-endian bytes, reading no further than size */
void ReadDitl(const unsigned char *ditl, size_t size, DialogLayout &layout);
/* a dialog built from a layout and made current */
DialogPtr NewDialogFromLayout(const DialogLayout &layout, DialogUpdateProc updateProc, DialogEventProc eventProc);
