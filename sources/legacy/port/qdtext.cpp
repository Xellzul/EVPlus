/* qdtext.cpp -- text in a font of the font cache: the setup port/textlayout.cpp draws with, and the widths,
   wrapped heights and line heights. Notes: Research/notes/toolbox.md */

#include <vector>
#include "burger.h"
#include "engine/text/fontraster.hpp"
#include "textlayout.h"

namespace TextLayout {

namespace {

constexpr short kFallbackFont = 0;      /* the system font's number */
constexpr Unit kCapital = { 'H', 'H' };      /* the letter a capital's height is read from */

/* the font at its size times scale, font 0 when the font cache has no such face; a scaled font never takes a
   bitmap strike, so its glyphs are the same outlines at every scale */
bool FontAt(const Font &font, double scale, FontSpec *spec)
{
    short size = DeviceSize(font.size, scale);

    if (!GetFont(font.id, size, font.face, spec) && !GetFont(kFallbackFont, size, font.face, spec))
        return false;
    if (scale != 1.0)
        spec->flags |= RasterFlag::NoStrike;
    return true;
}

/* the font at its own size, with its ascent and descent */
struct Metrics {
    FontSpec spec;
    RasterMetrics heights;
};

bool MetricsOf(const Font &font, Metrics *metrics)
{
    if (!FontAt(font, 1.0, &metrics->spec))
        return false;
    metrics->heights = metrics->spec.Metrics();
    return true;
}

/* the device advances of the glyphs Draw draws for these characters */
int DeviceWidthOf(const Font &font, const UI::Mapping &map, const Unit *units, int count)
{
    FontSpec glyphs;

    if (!FontAt(font, map.ScaleY(), &glyphs))
        return 0;
    return Width(glyphs, units, count);
}

/* BUG (exe, all Windows versions): the ANSI measures take the bytes as ANSI text with '&' as an accelerator mark,
   while Draw draws them as Mac Roman with '&' shown: text with characters above 0x7f or with an '&' is measured at
   another width than it is drawn. */
int AnsiWidth(const Font &font, const UI::Mapping &map, const char *text, int count)
{
    if (count <= 0)
        return 0;
    std::vector<Unit> units(count);
    return DeviceWidthOf(font, map, units.data(), FromAnsi(text, count, units.data()));
}

/* the device advances Draw draws the first count bytes with */
int MacRomanWidth(const Font &font, const UI::Mapping &map, const char *text, int count)
{
    if (count <= 0)
        return 0;
    std::vector<Unit> units(count);
    FromMacRoman(text, count, units.data());
    return DeviceWidthOf(font, map, units.data(), count);
}

} // namespace

bool SetupFor(const Font &font, const PixMap &pix, Setup *setup)
{
    Metrics metrics;

    if (!MetricsOf(font, &metrics) || !FontAt(font, UI::Mapping(pix).ScaleY(), &setup->glyphs))
        return false;
    setup->ascent = metrics.heights.ascent;
    setup->descent = metrics.heights.descent;
    setup->size = font.size;
    setup->width = pix.width;
    setup->height = pix.height;
    setup->left = pix.bounds.left;
    setup->top = pix.bounds.top;
    return true;
}

// FUNCTION: EVNOVA 0x004bcb00
short MeasureAnsi(const Font &font, const PixMap &pix, const char *text)
{
    if (text == NULL || text[0] == 0)
        return 0;
    UI::Mapping map(pix);
    return ClampShort(map.LogicalLength(AnsiWidth(font, map, text, (int)strlen(text))));
}

short MeasureMacRoman(const Font &font, const PixMap &pix, const char *text, int count)
{
    if (text == NULL || count <= 0)
        return 0;
    UI::Mapping map(pix);
    return ClampShort(map.LogicalLength(MacRomanWidth(font, map, text, count)));
}

int MacRomanDeviceWidth(const Font &font, const PixMap &pix, const char *text, int count)
{
    if (text == NULL || count <= 0)
        return 0;
    return MacRomanWidth(font, UI::Mapping(pix), text, count);
}

// FUNCTION: EVNOVA 0x004bcc70
int WrappedHeight(const Font &font, const PixMap &pix, const char *text, int count, int width)
{
    if (text == NULL || count <= 0)
        return 0;
    UI::Mapping map(pix);
    Metrics metrics;
    FontSpec glyphs;
    if (!MetricsOf(font, &metrics) || !FontAt(font, map.ScaleY(), &glyphs))
        return 0;
    std::vector<Unit> units(count);
    int characters = FromAnsi(text, count, units.data());
    int lines = 0;
    int start = 0;
    int end;
    int next;
    while (NextLine(map, glyphs, units.data(), characters, start, width, &end, &next)) {
        lines++;
        start = next;
    }
    return lines * (metrics.heights.ascent + metrics.heights.descent);
}

int SpansHeight(const Font &font, const PixMap &pix, const void *text, uint32_t count, const Rect &box)
{
    if (text == NULL || count == 0)
        return 0;
    Setup setup;
    if (!SetupFor(font, pix, &setup))
        return 0;
    Pen unused = {};
    return Draw(NULL, UI::Mapping(pix), setup, text, count, &box, true, 0, NULL, 0, unused);
}

int LineHeight(const Font &font)
{
    Metrics metrics;

    if (!MetricsOf(font, &metrics))
        return 0;
    return metrics.heights.ascent + metrics.heights.descent;
}

short CapsCenteredV(const Font &font, short top, short bottom)
{
    Metrics metrics;

    if (!MetricsOf(font, &metrics))
        return (short)((top + bottom) / 2);
    const RasterGlyph *capital = GlyphOf(metrics.spec, kCapital);
    int capHeight = capital != NULL ? capital->top : metrics.heights.ascent;
    return (short)((top + bottom + capHeight) / 2 + font.size - metrics.heights.ascent);
}

} // namespace TextLayout
