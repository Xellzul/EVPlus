#include <cstddef>
#include <utility>
#include "engine/core/asciicase.hpp"
#include "engine/text/fonterror.hpp"
#include "engine/text/fontlibrary.hpp"
#include "engine/text/fontraster.hpp"

namespace {

constexpr int kPlain = 0;
constexpr int kBold = 1;
constexpr int kWrongWeightCost = 1;
constexpr int kItalicCost = 2;              // an italic is further off than a wrong weight

// where a font came from, in the log
constexpr const char *kFromFile = "font file";
constexpr const char *kFromInstalled = "installed";
constexpr const char *kFromLookAlike = "installed look-alike";

} // namespace

FontLibrary::FontLibrary(std::vector<FontFile> fontFiles, const std::string &fallbackFamily, Installed installedFont,
                         LogSink logSink)
    : fallback(fallbackFamily), installed(installedFont), log(logSink)
{
    for (FontFile &file : fontFiles) {
        RasterFont *font = Open(std::move(file.bytes), nullptr, file.label);

        if (font != nullptr)
            files.push_back(font);
    }
    for (int style = kPlain; style < kStyleCount; style++) {
        const bool bold = style == kBold;

        fallbackSources[style] = "";
        fallbackFaces[style] = Named(fallback, bold, &fallbackSources[style]);
        if (fallbackFaces[style] == nullptr) {
            fallbackSources[style] = kFromLookAlike;
            std::vector<uint8_t> bytes = installed(fallback, bold, true);
            if (!bytes.empty())
                fallbackFaces[style] = Open(std::move(bytes), nullptr, fallback);
        }
    }
    if (fallbackFaces[kPlain] == nullptr) {
        throw FontError("no font of the family \"" + fallback + "\": no font file, none installed and no look-alike");
    }
    if (fallbackFaces[kBold] == nullptr) {
        fallbackFaces[kBold] = fallbackFaces[kPlain];
        fallbackSources[kBold] = fallbackSources[kPlain];
    }
}

FontLibrary::~FontLibrary() = default;

int FontLibrary::FamilyId(const std::string &name) noexcept
{
    for (size_t i = 0; i < families.size(); i++) {
        if (AsciiCase::Same(families[i].name, name))
            return (int)i;
    }
    families.push_back({ name });
    return (int)families.size() - 1;
}

int FontLibrary::FamilyCount() const noexcept
{
    return (int)families.size();
}

// the plain face first: it decides the family's log line
RasterFont &FontLibrary::Font(int id, bool bold) noexcept
{
    Family &family = families[(size_t)id];
    const int style = bold ? kBold : kPlain;

    if (family.faces[kPlain] == nullptr)
        Resolve(family, kPlain);
    if (family.faces[style] == nullptr)
        Resolve(family, style);
    return *family.faces[style];
}

// nullptr when `bytes` is no font; logs the reason
RasterFont *FontLibrary::Open(std::vector<uint8_t> bytes, const char *family, const std::string &label)
{
    try {
        fonts.push_back(std::make_unique<RasterFont>(std::move(bytes), family));
        return fonts.back().get();
    } catch (const FontError &error) {
        log("font: \"" + label + "\" not opened: " + error.what());
        return nullptr;
    }
}

// closest in weight and slant, the first on a tie; nullptr = none
RasterFont *FontLibrary::ClosestFile(const std::string &name, bool bold) const
{
    RasterFont *best = nullptr;
    int bestMiss = 0;

    for (RasterFont *font : files) {
        if (!AsciiCase::Same(font->Family(), name))
            continue;
        int miss = (font->IsBold() != bold ? kWrongWeightCost : 0) + (font->IsItalic() ? kItalicCost : 0);
        if (best == nullptr || miss < bestMiss) {
            best = font;
            bestMiss = miss;
        }
    }
    return best;
}

// nullptr = none; an empty name is no family
RasterFont *FontLibrary::Named(const std::string &name, bool bold, const char **source)
{
    if (name.empty())
        return nullptr;
    RasterFont *font = ClosestFile(name, bold);
    if (font != nullptr) {
        *source = kFromFile;
        return font;
    }
    *source = kFromInstalled;
    std::vector<uint8_t> bytes = installed(name, bold, false);
    if (bytes.empty())
        return nullptr;
    return Open(std::move(bytes), name.c_str(), name);
}

// the family's own font, else the fallback's; only the plain face logs, and not when it is the family's own font file
void FontLibrary::Resolve(Family &family, int style)
{
    const char *source = "";
    RasterFont *font = nullptr;
    bool own = AsciiCase::Same(family.name, fallback);

    if (!own)
        font = Named(family.name, style == kBold, &source);
    own = own || font != nullptr;
    if (font == nullptr) {
        font = fallbackFaces[style];
        source = fallbackSources[style];
    }
    family.faces[style] = font;
    if (style == kPlain && !(own && source == kFromFile))
        log("font: asked for \"" + family.name + "\", drawn with \"" + font->Family() + "\" (" + source + ")");
}
