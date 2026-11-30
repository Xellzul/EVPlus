/* dialoglayout.cpp -- DLOG and DITL resources read into a DialogLayout */
#include "dialoglayout.h"
#include "endianswap.h"
#include "text.h"

namespace {

/* DLOG: an 8-byte bounds rect, procID, visible, goAway, a 4-byte refCon, then the DITL id */
constexpr size_t kDlogBounds = 0;
constexpr size_t kDlogDitlID = 18;

/* DITL: the item count less one, then the entries */
constexpr size_t kDitlFirstEntry = 2;

/* DITL entry: a 4-byte placeholder, an 8-byte box, the kind byte, then the data as a Pascal string, padded to an
   even size */
constexpr size_t kDitlEntryBox = 4;
constexpr size_t kDitlEntryKind = 12;
constexpr size_t kDitlEntryData = 13;            /* the length byte, then the data */
constexpr size_t kDitlEntryHead = kDitlEntryData + 1;

/* the bytes needed for a resource id */
constexpr size_t kResIDSize = 2;

/* a big-endian rect: top, left, bottom, right */
Rect BigEndianRect(const unsigned char *p)
{
    Rect r;
    r.top = BigEndianShort(p);
    r.left = BigEndianShort(p + 2);
    r.bottom = BigEndianShort(p + 4);
    r.right = BigEndianShort(p + 6);
    return r;
}

/* control, icon and picture: the kinds that carry a resource id */
bool IsResourceKind(ItemKind kind)
{
    return kind == ItemKind::Control || kind == ItemKind::Icon || kind == ItemKind::Picture;
}

}

bool IsTextKind(ItemKind kind)
{
    return kind == ItemKind::Button || kind == ItemKind::CheckBox || kind == ItemKind::Radio ||
           kind == ItemKind::StaticText || kind == ItemKind::EditText;
}

bool ReadDlog(const unsigned char *dlog, size_t size, DialogLayout &layout, short &ditlID)
{
    if (dlog == nullptr || size < kDlogDitlID + kResIDSize)
        return false;
    Rect bounds = BigEndianRect(dlog + kDlogBounds);
    layout.width = (short)(bounds.right - bounds.left);
    layout.height = (short)(bounds.bottom - bounds.top);
    ditlID = BigEndianShort(dlog + kDlogDitlID);
    return true;
}

/* each entry's data is skipped by its length byte; an entry that does not fit in size ends the list */
void ReadDitl(const unsigned char *ditl, size_t size, DialogLayout &layout)
{
    if (ditl == nullptr || size < kDitlFirstEntry)
        return;
    int32_t count = BigEndianShort(ditl) + 1;
    size_t offset = kDitlFirstEntry;
    for (int32_t i = 0; i < count; i++) {
        if (size - offset < kDitlEntryHead)
            return;
        const unsigned char *entry = ditl + offset;
        const unsigned char *data = entry + kDitlEntryData;
        size_t length = data[0];
        if (size - offset - kDitlEntryHead < length)
            return;
        LayoutItem item;
        item.box = BigEndianRect(entry + kDitlEntryBox);
        item.disabled = (entry[kDitlEntryKind] & kItemDisabledBit) != 0;
        item.kind = KindFromByte(entry[kDitlEntryKind]);
        if (IsTextKind(item.kind)) {
            item.text = FromPascalToNul(data);
        } else if (IsResourceKind(item.kind)) {
            item.hasResID = length >= kResIDSize;
            item.resID = item.hasResID ? BigEndianShort(data + 1) : 0;
        }
        offset += kDitlEntryHead + length;
        /* entries start on even offsets */
        if ((offset & 1) != 0)
            offset += 1;
        layout.items.push_back(item);
        if (offset > size)
            return;
    }
}
