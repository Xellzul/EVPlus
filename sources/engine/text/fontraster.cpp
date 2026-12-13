/* fontraster.cpp -- glyphs out of font files, on FreeType, measured as Windows GDI measures them:
   - the size is the em in pixels
   - ascent and descent: the VDMX table's values for that size, else the OS/2 table's Windows values, rounded
   - a missing bold: the glyph drawn twice, a pixel apart */

#include <ft2build.h>
#include FT_FREETYPE_H
#include FT_TRUETYPE_TABLES_H
#include FT_TRUETYPE_TAGS_H
#include <algorithm>
#include <cctype>
#include <functional>
#include <string_view>
#include <utility>
#include "engine/core/bigendian.hpp"
#include "engine/text/fontraster.hpp"

namespace {

constexpr int kPixelFractionBits = 6;       /* FreeType's 26.6: a pixel is 64 units */
constexpr FT_Long kHalfPixel = 32;          /* added before the fraction is dropped: rounds to the nearest */
constexpr uint8_t kFullCoverage = 255;
constexpr int kBitsPerByte = 8;
constexpr unsigned kTopBit = 0x80;          /* a one-bit bitmap's leftmost pixel of a byte */
constexpr FT_Long kFirstFace = 0;           /* the face a font file opens as */
constexpr FT_UInt kMissingGlyph = 0;        /* the glyph every font draws for a character it lacks */
constexpr FT_UInt kWidthAsHeight = 0;       /* a pixel size's width: the same as its height */
constexpr FT_Long kTableStart = 0;          /* a font table read from its first byte */

/* FreeType, started on first use and kept while the program runs; nullptr = it could not start */
FT_Library Library()
{
    static FT_Library library = [] {
        FT_Library started = nullptr;
        return FT_Init_FreeType(&started) == 0 ? started : nullptr;
    }();
    return library;
}

/* two names alike, ignoring ASCII case */
bool SameName(std::string_view a, std::string_view b)
{
    return std::equal(a.begin(), a.end(), b.begin(), b.end(),
                      [](char x, char y) { return std::tolower((unsigned char)x) == std::tolower((unsigned char)y); });
}

/* a 26.6 length in whole pixels, the nearest */
int RoundToPixels(FT_Long length)
{
    return (int)((length + kHalfPixel) >> kPixelFractionBits);
}

/* a bitmap this file can read: one bit or one byte a pixel */
bool IsMonoOrGray(const FT_Bitmap &bitmap)
{
    return bitmap.pixel_mode == FT_PIXEL_MODE_MONO || bitmap.pixel_mode == FT_PIXEL_MODE_GRAY;
}

/* one pixel of a one-bit bitmap's row */
bool MonoPixel(const uint8_t *row, int x)
{
    return (row[x / kBitsPerByte] & (kTopBit >> (x % kBitsPerByte))) != 0;
}

/* The VDMX table: the font maker's own top and bottom for each pixel size, so that scaling and rounding need
   not be guessed. All numbers big-endian. A header, then a ratio record and a group offset for each ratio,
   then the groups: a group header and one entry for each pixel size. */
constexpr size_t kVdmxHeaderSize = 6;       /* version, numRecs, numRatios: 16 bits each */
constexpr size_t kVdmxNumRatiosAt = 4;
constexpr size_t kVdmxRatioSize = 4;        /* charset, xRatio, yStartRatio, yEndRatio: a byte each */
constexpr size_t kVdmxXRatioAt = 1;
constexpr size_t kVdmxYStartRatioAt = 2;
constexpr size_t kVdmxYEndRatioAt = 3;
constexpr size_t kVdmxOffsetSize = 2;       /* a group's place, from the table's start */
constexpr size_t kVdmxGroupHeaderSize = 4;  /* recs: 16 bits; startsz, endsz: a byte each */
constexpr size_t kVdmxEntrySize = 6;        /* yPelHeight, yMax, yMin: 16 bits each */
constexpr size_t kVdmxYMaxAt = 2;
constexpr size_t kVdmxYMinAt = 4;

/* a ratio record for square pixels: the one for every ratio, or 1:1 */
bool VdmxRatioIsSquare(const uint8_t *ratio)
{
    unsigned x = ratio[kVdmxXRatioAt];
    unsigned yStart = ratio[kVdmxYStartRatioAt];
    unsigned yEnd = ratio[kVdmxYEndRatioAt];

    return (x == 0 && yStart == 0 && yEnd == 0) || (x == 1 && yStart <= 1 && yEnd >= 1);
}

} // namespace

RasterFont::RasterFont(std::vector<uint8_t> bytes) : file(std::move(bytes))
{
}

RasterFont::~RasterFont()
{
    if (face != nullptr)
        FT_Done_Face(face);
}

RasterFont *RasterFont::Open(std::vector<uint8_t> bytes, const char *family)
{
    if (bytes.empty())
        return nullptr;
    FT_Library library = Library();

    if (library == nullptr)
        return nullptr;
    /* the face reads from the bytes where the font keeps them */
    RasterFont *font = new RasterFont(std::move(bytes));
    FT_Long size = (FT_Long)font->file.size();
    if (FT_New_Memory_Face(library, font->file.data(), size, kFirstFace, &font->face) != 0) {
        font->face = nullptr;
        delete font;
        return nullptr;
    }
    font->PickFamily(family);
    font->PickCharacterMap();
    font->LoadVdmx();
    return font;
}

/* a file of several fonts (.ttc): the one of that name, where the first is another */
void RasterFont::PickFamily(const char *family)
{
    FT_Long count = face->num_faces;

    if (family == nullptr || count <= 1 || SameName(Family(), family))
        return;
    for (FT_Long i = kFirstFace + 1; i < count; i++) {
        FT_Face member;

        if (FT_New_Memory_Face(Library(), file.data(), (FT_Long)file.size(), i, &member) != 0)
            continue;
        if (member->family_name != nullptr && SameName(member->family_name, family)) {
            FT_Done_Face(face);
            face = member;
            return;
        }
        FT_Done_Face(member);
    }
}

/* the Unicode character map, else the Mac Roman one */
void RasterFont::PickCharacterMap()
{
    if (FT_Select_Charmap(face, FT_ENCODING_UNICODE) != 0) {
        macRomanOnly = true;
        FT_Select_Charmap(face, FT_ENCODING_APPLE_ROMAN);
    }
}

/* the font's VDMX table copied out, when it has one */
void RasterFont::LoadVdmx()
{
    FT_ULong length = 0;

    if (FT_Load_Sfnt_Table(face, TTAG_VDMX, kTableStart, nullptr, &length) != 0 || length == 0)
        return;
    vdmx.resize(length);
    if (FT_Load_Sfnt_Table(face, TTAG_VDMX, kTableStart, vdmx.data(), &length) != 0)
        vdmx.clear();
}

const char *RasterFont::Family() const
{
    return face->family_name != nullptr ? face->family_name : "";
}

bool RasterFont::IsBold() const
{
    return (face->style_flags & FT_STYLE_FLAG_BOLD) != 0;
}

bool RasterFont::IsItalic() const
{
    return (face->style_flags & FT_STYLE_FLAG_ITALIC) != 0;
}

/* false = the font cannot be had at that size (one of bitmaps only, without that size) */
bool RasterFont::SetSize(int pixelSize)
{
    if (setSize != pixelSize) {
        setSize = 0;
        if (FT_Set_Pixel_Sizes(face, kWidthAsHeight, (FT_UInt)pixelSize) != 0)
            return false;
        setSize = pixelSize;
    }
    return true;
}

/* the size's entry in the VDMX group for square pixels; false = the size is not listed */
bool RasterFont::VdmxLookup(int pixelSize, RasterMetrics *metrics) const
{
    const uint8_t *table = vdmx.data();
    size_t size = vdmx.size();

    if (size < kVdmxHeaderSize)
        return false;
    size_t ratios = BigEndian::U16(table + kVdmxNumRatiosAt);
    size_t offsetsAt = kVdmxHeaderSize + ratios * kVdmxRatioSize;
    if (size < offsetsAt + ratios * kVdmxOffsetSize)
        return false;
    size_t ratio = 0;
    while (ratio < ratios && !VdmxRatioIsSquare(table + kVdmxHeaderSize + ratio * kVdmxRatioSize))
        ratio++;
    if (ratio == ratios)
        return false;
    size_t group = BigEndian::U16(table + offsetsAt + ratio * kVdmxOffsetSize);
    if (group + kVdmxGroupHeaderSize > size)
        return false;
    size_t entries = BigEndian::U16(table + group);
    size_t entriesAt = group + kVdmxGroupHeaderSize;
    if (entriesAt + entries * kVdmxEntrySize > size)
        return false;
    for (size_t i = 0; i < entries; i++) {
        const uint8_t *entry = table + entriesAt + i * kVdmxEntrySize;

        if ((int)BigEndian::U16(entry) == pixelSize) {
            metrics->ascent = BigEndian::S16(entry + kVdmxYMaxAt);
            metrics->descent = -BigEndian::S16(entry + kVdmxYMinAt);
            return true;
        }
    }
    return false;
}

RasterMetrics RasterFont::Metrics(int pixelSize)
{
    RasterMetrics metrics;

    if (VdmxLookup(pixelSize, &metrics))
        return metrics;
    if (!SetSize(pixelSize)) {
        metrics.ascent = pixelSize;
        metrics.descent = 0;
        return metrics;
    }
    /* the OS/2 table's Windows ascent and descent, the face's own where it has none */
    const TT_OS2 *os2 = (const TT_OS2 *)FT_Get_Sfnt_Table(face, FT_SFNT_OS2);
    int up;
    int down;
    if (os2 != nullptr && (os2->usWinAscent != 0 || os2->usWinDescent != 0)) {
        up = os2->usWinAscent;
        down = os2->usWinDescent;
    } else {
        up = face->ascender;
        down = -face->descender;
    }
    FT_Fixed scale = face->size->metrics.y_scale;
    metrics.ascent = RoundToPixels(FT_MulFix(up, scale));
    metrics.descent = RoundToPixels(FT_MulFix(down, scale));
    return metrics;
}

/* the glyph drawn into `made'; false = the font could not be set to that size, load or draw it */
bool RasterFont::MakeGlyph(const GlyphKey &key, CachedGlyph *made)
{
    bool bold = (key.flags & RasterFlag::Bold) != 0;
    bool smooth = (key.flags & RasterFlag::Smooth) != 0;
    bool noStrike = (key.flags & RasterFlag::NoStrike) != 0;

    if (!SetSize(key.pixelSize))
        return false;
    FT_UInt index = FT_Get_Char_Index(face, key.code);
    FT_Int32 load = smooth ? FT_LOAD_DEFAULT : FT_LOAD_TARGET_MONO;
    /* NoStrike passes the bitmap strike over in a font that has outlines */
    if (noStrike && FT_IS_SCALABLE(face))
        load |= FT_LOAD_NO_BITMAP;
    /* a glyph that does not load: the missing glyph in its place */
    if (FT_Load_Glyph(face, index, load) != 0 && FT_Load_Glyph(face, kMissingGlyph, load) != 0)
        return false;
    FT_GlyphSlot slot = face->glyph;
    /* an embedded bitmap that is neither one bit nor one byte a pixel: the outline instead */
    if (slot->format == FT_GLYPH_FORMAT_BITMAP && !IsMonoOrGray(slot->bitmap)
            && FT_Load_Glyph(face, index, load | FT_LOAD_NO_BITMAP) != 0)
        return false;
    if (slot->format != FT_GLYPH_FORMAT_BITMAP
            && FT_Render_Glyph(slot, smooth ? FT_RENDER_MODE_NORMAL : FT_RENDER_MODE_MONO) != 0)
        return false;
    const FT_Bitmap &bitmap = slot->bitmap;
    if (!IsMonoOrGray(bitmap))
        return false;

    /* a made-up bold is a pixel wider: the glyph once more, a pixel to the right */
    int drawnWidth = (int)bitmap.width;
    int width = drawnWidth + (bold && drawnWidth != 0 ? 1 : 0);
    int height = (int)bitmap.rows;
    bool mono = bitmap.pixel_mode == FT_PIXEL_MODE_MONO;
    made->coverage.assign((size_t)width * (size_t)height, 0);
    for (int y = 0; y < height; y++) {
        const uint8_t *row = bitmap.buffer + y * bitmap.pitch;
        uint8_t *out = made->coverage.data() + (size_t)y * (size_t)width;

        for (int x = 0; x < drawnWidth; x++) {
            if (mono)
                out[x] = MonoPixel(row, x) ? kFullCoverage : 0;
            else
                out[x] = row[x];
        }
        if (width != drawnWidth) {
            /* the second strike over the first: each pixel the stronger of itself and its left neighbour */
            for (int x = drawnWidth; x > 0; x--) {
                if (out[x - 1] > out[x])
                    out[x] = out[x - 1];
            }
        }
    }
    made->glyph.advance = RoundToPixels(slot->advance.x) + (bold ? 1 : 0);
    made->glyph.left = slot->bitmap_left;
    made->glyph.top = slot->bitmap_top;
    made->glyph.width = width;
    made->glyph.height = height;
    made->glyph.coverage = nullptr;
    return true;
}

size_t RasterFont::GlyphKeyHash::operator()(const GlyphKey &key) const
{
    /* code in the top 32 bits, the size and the flags below */
    uint64_t packed = (uint64_t)key.code << 32 | (uint64_t)(uint16_t)key.pixelSize << 8 | (uint8_t)key.flags;

    return std::hash<uint64_t>()(packed);
}

const RasterGlyph *RasterFont::Glyph(int pixelSize, int flags, unsigned unicode, unsigned macRoman)
{
    /* a font with only a Mac Roman map is asked by Mac Roman code: that code is the glyph's key */
    GlyphKey key = { macRomanOnly && macRoman != 0 ? macRoman : unicode, pixelSize, flags };
    auto found = glyphs.find(key);
    if (found != glyphs.end())
        return &found->second.glyph;
    /* a glyph that could not be made is not kept: it is tried again when asked for again */
    CachedGlyph made;
    if (!MakeGlyph(key, &made))
        return nullptr;
    /* the map never moves a glyph it holds: the record and its coverage stay where they are */
    CachedGlyph &kept = glyphs.emplace(key, std::move(made)).first->second;
    kept.glyph.coverage = kept.coverage.data();
    return &kept.glyph;
}
