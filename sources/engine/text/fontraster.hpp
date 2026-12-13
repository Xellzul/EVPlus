/* fontraster.hpp -- a font file opened with FreeType: its names, metrics and glyph bitmaps */
#pragma once

#include <cstddef>
#include <cstdint>
#include <unordered_map>
#include <vector>

struct FT_FaceRec_;                         /* FreeType's record of an open font */

/* a style the font file does not have, made up; whether edges are smoothed; whether strikes are used */
namespace RasterFlag {
constexpr int Bold = 1;                     /* the glyph smeared a pixel to the right, a pixel wider */
constexpr int Smooth = 4;                   /* grey edges; without it a pixel is on or off */
constexpr int NoStrike = 8;                 /* the outline even where the font has a bitmap strike */
}

/* one glyph, kept by the font as long as the font lives */
struct RasterGlyph {
    int advance;                            /* pixels to the next glyph's origin */
    int left;                               /* the bitmap's left edge, from the origin */
    int top;                                /* its top edge, above the baseline */
    int width;
    int height;
    const uint8_t *coverage;                /* width * height bytes, 0 = clear .. 255 = full */
};

/* a font's height above and below the baseline, in pixels */
struct RasterMetrics {
    int ascent;
    int descent;
};

/* one font file, opened */
class RasterFont {
public:
    /* The bytes of a font file; nullptr = they are no font, or FreeType could not start.
       A file of several fonts (.ttc) opens as the one of that family name, as its first when there is none or
       `family' is nullptr. */
    static RasterFont *Open(std::vector<uint8_t> bytes, const char *family);
    ~RasterFont();
    RasterFont(const RasterFont &) = delete;
    RasterFont &operator=(const RasterFont &) = delete;

    const char *Family() const;             /* "Geneva" */
    bool IsBold() const;                    /* the file itself is a bold */
    bool IsItalic() const;

    /* the font's height above and below the baseline at this size */
    RasterMetrics Metrics(int pixelSize);

    /* `unicode' is looked up in the font's Unicode character map; a font that has only a Mac Roman map is asked
       for `macRoman' (0 = it has no Mac Roman code). nullptr = no glyph could be made: the font could not be
       set to that size, load or draw it. */
    const RasterGlyph *Glyph(int pixelSize, int flags, unsigned unicode, unsigned macRoman);

private:
    struct GlyphKey {
        unsigned code;                      /* what the font's character map is asked for */
        int pixelSize;
        int flags;                          /* RasterFlag */

        bool operator==(const GlyphKey &other) const
        {
            return code == other.code && pixelSize == other.pixelSize && flags == other.flags;
        }
    };
    struct GlyphKeyHash {
        size_t operator()(const GlyphKey &key) const;
    };
    struct CachedGlyph {
        RasterGlyph glyph;
        std::vector<uint8_t> coverage;      /* what glyph.coverage points to: never resized once cached */
    };

    explicit RasterFont(std::vector<uint8_t> bytes);
    void PickFamily(const char *family);
    void PickCharacterMap();
    void LoadVdmx();
    bool SetSize(int pixelSize);
    bool VdmxLookup(int pixelSize, RasterMetrics *metrics) const;
    bool MakeGlyph(const GlyphKey &key, CachedGlyph *made);

    std::vector<uint8_t> file;              /* the font file: the face reads from it as long as it is open */
    FT_FaceRec_ *face = nullptr;
    std::vector<uint8_t> vdmx;              /* the VDMX table, empty when the font has none */
    bool macRomanOnly = false;              /* no Unicode character map: asked by Mac Roman code */
    int setSize = 0;                        /* the size the face is set to now, 0 = none */
    std::unordered_map<GlyphKey, CachedGlyph, GlyphKeyHash> glyphs;
};

/* what a text call draws with */
struct FontSpec {
    RasterFont *font;
    int pixelSize;                          /* the em, in pixels */
    int flags;                              /* RasterFlag */

    /* the font's ascent and descent at this size */
    RasterMetrics Metrics() const { return font->Metrics(pixelSize); }
    /* the glyph for this character at this size and style */
    const RasterGlyph *Glyph(unsigned unicode, unsigned macRoman) const
    {
        return font->Glyph(pixelSize, flags, unicode, macRoman);
    }
};
