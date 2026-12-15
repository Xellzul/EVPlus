// FreeType glyphs measured like Windows GDI: size = em in pixels; ascent and descent from VDMX,
// else the OS/2 Windows values, else the face's; bold = drawn twice, a pixel apart

#include <ft2build.h>
#include FT_FREETYPE_H
#include FT_TRUETYPE_TABLES_H
#include FT_TRUETYPE_TAGS_H
#include <algorithm>
#include <cctype>
#include <functional>
#include <string>
#include <string_view>
#include <utility>
#include "engine/core/bigendian.hpp"
#include "engine/text/fonterror.hpp"
#include "engine/text/fontraster.hpp"

namespace {

constexpr int kPixelFractionBits = 6;       // 26.6 fixed point
constexpr FT_Long kHalfPixel = 32;          // makes the shift round to nearest
constexpr uint8_t kFullCoverage = 255;
constexpr int kBitsPerByte = 8;
constexpr unsigned kTopBit = 0x80;          // leftmost pixel of a mono byte
constexpr FT_Long kFirstFace = 0;
constexpr FT_UInt kMissingGlyph = 0;        // .notdef
constexpr FT_UInt kWidthAsHeight = 0;       // 0 = same as height
constexpr FT_Long kTableStart = 0;

// started once; throws FontError on failure
FT_Library Library()
{
    static FT_Error error = 0;
    static FT_Library library = [] {
        FT_Library started = nullptr;
        error = FT_Init_FreeType(&started);
        return error == 0 ? started : nullptr;
    }();
    if (library == nullptr)
        throw FontError("FreeType could not start (error " + std::to_string(error) + ")", error);
    return library;
}

// ignoring ASCII case
bool SameName(std::string_view a, std::string_view b)
{
    return std::equal(a.begin(), a.end(), b.begin(), b.end(),
                      [](char x, char y) { return std::tolower((unsigned char)x) == std::tolower((unsigned char)y); });
}

// `length` in 26.6
int RoundToPixels(FT_Long length)
{
    return (int)((length + kHalfPixel) >> kPixelFractionBits);
}

// the formats MakeGlyph can copy
bool IsMonoOrGray(const FT_Bitmap &bitmap)
{
    return bitmap.pixel_mode == FT_PIXEL_MODE_MONO || bitmap.pixel_mode == FT_PIXEL_MODE_GRAY;
}

bool MonoPixel(const uint8_t *row, int x)
{
    return (row[x / kBitsPerByte] & (kTopBit >> (x % kBitsPerByte))) != 0;
}

// VDMX: the font maker's ascent and descent per size. big-endian: header, ratio records,
// group offsets, groups (header + one entry per size)
constexpr size_t kVdmxHeaderSize = 6;       // version, numRecs, numRatios: 16 bits each
constexpr size_t kVdmxNumRatiosAt = 4;
constexpr size_t kVdmxRatioSize = 4;        // charset, xRatio, yStartRatio, yEndRatio: a byte each
constexpr size_t kVdmxXRatioAt = 1;
constexpr size_t kVdmxYStartRatioAt = 2;
constexpr size_t kVdmxYEndRatioAt = 3;
constexpr size_t kVdmxOffsetSize = 2;       // from the table start
constexpr size_t kVdmxGroupHeaderSize = 4;  // recs: 16 bits; startsz, endsz: a byte each
constexpr size_t kVdmxEntrySize = 6;        // yPelHeight, yMax, yMin: 16 bits each
constexpr size_t kVdmxYMaxAt = 2;
constexpr size_t kVdmxYMinAt = 4;

// covers 1:1 (all zero = every ratio); first match wins
bool VdmxRatioIsSquare(const uint8_t *ratio)
{
    unsigned x = ratio[kVdmxXRatioAt];
    unsigned yStart = ratio[kVdmxYStartRatioAt];
    unsigned yEnd = ratio[kVdmxYEndRatioAt];

    return (x == 0 && yStart == 0 && yEnd == 0) || (x == 1 && yStart <= 1 && yEnd >= 1);
}

} // namespace

void RasterFont::CloseFace::operator()(FT_FaceRec_ *open) const noexcept
{
    FT_Done_Face(open);
}

RasterFont::RasterFont(std::vector<uint8_t> bytes, const char *family) : file(std::move(bytes))
{
    if (file.empty())
        throw FontError("the file is empty or was not read", 0);
    FT_Library library = Library();
    FT_Face opened = nullptr;
    FT_Error error = FT_New_Memory_Face(library, file.data(), (FT_Long)file.size(), kFirstFace, &opened);
    if (error != 0)
        throw FontError("not a font file (FreeType error " + std::to_string(error) + ")", error);
    face.reset(opened);
    PickFamily(family);
    PickCharacterMap();
    LoadVdmx();
}

RasterFont::~RasterFont() = default;

// .ttc: switches to `family`, else stays on the first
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
            face.reset(member);
            return;
        }
        FT_Done_Face(member);
    }
}

// Unicode, else Mac Roman
void RasterFont::PickCharacterMap()
{
    if (FT_Select_Charmap(face.get(), FT_ENCODING_UNICODE) != 0) {
        macRomanOnly = true;
        FT_Select_Charmap(face.get(), FT_ENCODING_APPLE_ROMAN);
    }
}

void RasterFont::LoadVdmx()
{
    FT_ULong length = 0;

    if (FT_Load_Sfnt_Table(face.get(), TTAG_VDMX, kTableStart, nullptr, &length) != 0 || length == 0)
        return;
    vdmx.resize(length);
    if (FT_Load_Sfnt_Table(face.get(), TTAG_VDMX, kTableStart, vdmx.data(), &length) != 0)
        vdmx.clear();
}

const char *RasterFont::Family() const noexcept
{
    return face->family_name != nullptr ? face->family_name : "";
}

bool RasterFont::IsBold() const noexcept
{
    return (face->style_flags & FT_STYLE_FLAG_BOLD) != 0;
}

bool RasterFont::IsItalic() const noexcept
{
    return (face->style_flags & FT_STYLE_FLAG_ITALIC) != 0;
}

// false below 1 px or when the font lacks the size (bitmap-only fonts)
bool RasterFont::SetSize(int pixelSize)
{
    if (pixelSize < 1)
        return false;
    if (setSize != pixelSize) {
        setSize = 0;
        if (FT_Set_Pixel_Sizes(face.get(), kWidthAsHeight, (FT_UInt)pixelSize) != 0)
            return false;
        setSize = pixelSize;
    }
    return true;
}

// false (metrics untouched) when there is no usable entry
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

RasterMetrics RasterFont::Metrics(int pixelSize) noexcept
{
    RasterMetrics metrics;

    if (pixelSize < 1)
        return RasterMetrics{ 0, 0 };
    if (VdmxLookup(pixelSize, &metrics))
        return metrics;
    if (!SetSize(pixelSize)) {
        metrics.ascent = pixelSize;
        metrics.descent = 0;
        return metrics;
    }
    // Windows metrics: OS/2 values, else the face's
    const TT_OS2 *os2 = (const TT_OS2 *)FT_Get_Sfnt_Table(face.get(), FT_SFNT_OS2);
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

// leaves glyph.coverage nullptr for the caller; false when it cannot be drawn
bool RasterFont::MakeGlyph(const GlyphKey &key, CachedGlyph *made)
{
    bool bold = (key.flags & RasterFlag::Bold) != 0;
    bool smooth = (key.flags & RasterFlag::Smooth) != 0;
    bool noStrike = (key.flags & RasterFlag::NoStrike) != 0;

    if (!SetSize(key.pixelSize))
        return false;
    FT_UInt index = FT_Get_Char_Index(face.get(), key.code);
    FT_Int32 load = smooth ? FT_LOAD_DEFAULT : FT_LOAD_TARGET_MONO;
    // only when there is an outline
    if (noStrike && FT_IS_SCALABLE(face.get()))
        load |= FT_LOAD_NO_BITMAP;
    // else .notdef
    if (FT_Load_Glyph(face.get(), index, load) != 0 && FT_Load_Glyph(face.get(), kMissingGlyph, load) != 0)
        return false;
    FT_GlyphSlot slot = face->glyph;
    // unusable bitmap format: use the outline
    if (slot->format == FT_GLYPH_FORMAT_BITMAP && !IsMonoOrGray(slot->bitmap)
            && FT_Load_Glyph(face.get(), index, load | FT_LOAD_NO_BITMAP) != 0)
        return false;
    if (slot->format != FT_GLYPH_FORMAT_BITMAP
            && FT_Render_Glyph(slot, smooth ? FT_RENDER_MODE_NORMAL : FT_RENDER_MODE_MONO) != 0)
        return false;
    const FT_Bitmap &bitmap = slot->bitmap;
    if (!IsMonoOrGray(bitmap))
        return false;

    // made-up bold: one pixel wider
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
            // second copy: each pixel the max of itself and its left neighbour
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
    uint64_t packed = (uint64_t)key.code << 32 | (uint64_t)(uint16_t)key.pixelSize << 8 | (uint8_t)key.flags;

    return std::hash<uint64_t>()(packed);
}

const RasterGlyph *RasterFont::Glyph(int pixelSize, int flags, unsigned unicode, unsigned macRoman) noexcept
{
    // Mac-Roman-only fonts are keyed by Mac Roman code
    GlyphKey key = { macRomanOnly && macRoman != 0 ? macRoman : unicode, pixelSize, flags };
    auto found = glyphs.find(key);
    if (found != glyphs.end())
        return &found->second.glyph;
    // failures are not cached
    CachedGlyph made;
    if (!MakeGlyph(key, &made))
        return nullptr;
    // map elements never move: returned pointers stay valid
    CachedGlyph &kept = glyphs.emplace(key, std::move(made)).first->second;
    kept.glyph.coverage = kept.coverage.data();
    return &kept.glyph;
}
