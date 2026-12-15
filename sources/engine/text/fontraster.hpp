// a FreeType font: metrics and glyph bitmaps
#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <unordered_map>
#include <vector>
#include "engine/core/throws.hpp"

struct FT_FaceRec_;                         ///< FT_Face's record; spares the FreeType include

/// RasterFont::Glyph flags
namespace RasterFlag {
constexpr int Bold = 1;                     ///< made-up bold, one pixel wider
constexpr int Smooth = 4;                   ///< anti-aliased
constexpr int NoStrike = 8;                 ///< skip embedded bitmaps (scalable fonts)
}

/// owned by the font, valid while it lives
struct RasterGlyph {
    int advance;                            ///< pixels to the next origin
    int left;                               ///< from the origin
    int top;                                ///< above the baseline
    int width;
    int height;
    const uint8_t *coverage;                ///< width * height, 0..255
};

/// pixels above and below the baseline
struct RasterMetrics {
    int ascent;
    int descent;
};

/// one font; glyphs cached by size and style
class RasterFont {
public:
    /// throws FontError when `bytes` is no font; in a .ttc picks `family`, else the first
    RasterFont(std::vector<uint8_t> bytes, const char *family) EV_THROWS;
    ~RasterFont();
    RasterFont(const RasterFont &) = delete;
    RasterFont &operator=(const RasterFont &) = delete;

    const char *Family() const noexcept;    ///< e.g. "Geneva"; "" when none
    bool IsBold() const noexcept;           ///< real bold, not RasterFlag::Bold
    bool IsItalic() const noexcept;

    /// {pixelSize, 0} when neither VDMX nor the font has the size; {0, 0} below 1 px
    RasterMetrics Metrics(int pixelSize) noexcept;

    /// cached; nullptr when it cannot be drawn. Mac-Roman-only fonts use `macRoman` unless it is 0
    const RasterGlyph *Glyph(int pixelSize, int flags, unsigned unicode, unsigned macRoman) noexcept;

private:
    struct GlyphKey {
        unsigned code;                      ///< character map code
        int pixelSize;
        int flags;                          ///< RasterFlag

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
        std::vector<uint8_t> coverage;      ///< glyph.coverage points here; never resized
    };

    struct CloseFace {
        void operator()(FT_FaceRec_ *open) const noexcept;
    };

    void PickFamily(const char *family);
    void PickCharacterMap();
    void LoadVdmx();
    bool SetSize(int pixelSize);
    bool VdmxLookup(int pixelSize, RasterMetrics *metrics) const;
    bool MakeGlyph(const GlyphKey &key, CachedGlyph *made);

    std::vector<uint8_t> file;              ///< the face reads from it
    std::unique_ptr<FT_FaceRec_, CloseFace> face;   ///< after `file`: closes first
    std::vector<uint8_t> vdmx;              ///< empty when none
    bool macRomanOnly = false;              ///< no Unicode map
    int setSize = 0;                        ///< 0 = none
    std::unordered_map<GlyphKey, CachedGlyph, GlyphKeyHash> glyphs;
};

/// a font at one size and style
struct FontSpec {
    RasterFont *font;                       ///< not owned
    int pixelSize;                          ///< em in pixels
    int flags;                              ///< RasterFlag

    RasterMetrics Metrics() const noexcept { return font->Metrics(pixelSize); }
    const RasterGlyph *Glyph(unsigned unicode, unsigned macRoman) const noexcept
    {
        return font->Glyph(pixelSize, flags, unicode, macRoman);
    }
};
