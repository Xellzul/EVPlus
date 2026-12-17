// the font each family name is drawn with
#pragma once

#include <cstdint>
#include <memory>
#include <string>
#include <vector>
#include "engine/core/throws.hpp"

class RasterFont;

/// a font file handed to FontLibrary
struct FontFile {
    std::vector<uint8_t> bytes;
    std::string label;                      ///< its name in the log
};

/// owns every font it opens; none moves or is freed while it lives; main thread only
class FontLibrary {
public:
    /// installed bytes of `family`, its bold face when `bold`; `lookAlike`: the system's stand-in; empty = none
    using Installed = std::vector<uint8_t> (*)(const std::string &family, bool bold, bool lookAlike);
    using LogSink = void (*)(const std::string &line);

    /// throws FontError when `fallbackFamily` has no plain face anywhere; files that do not open are logged and
    /// skipped
    FontLibrary(std::vector<FontFile> fontFiles, const std::string &fallbackFamily, Installed installedFont,
                LogSink logSink) EV_THROWS;
    ~FontLibrary();
    FontLibrary(const FontLibrary &) = delete;
    FontLibrary &operator=(const FontLibrary &) = delete;

    int FamilyId(const std::string &name) noexcept;     ///< from 0 in first-ask order; ASCII case ignored
    int FamilyCount() const noexcept;
    RasterFont &Font(int id, bool bold) noexcept;        ///< 0 <= id < FamilyCount(); resolved once per style

private:
    static constexpr int kStyleCount = 2;

    struct Family {
        std::string name;                           ///< first spelling asked for
        RasterFont *faces[kStyleCount] = {};        ///< nullptr = not resolved yet
    };
    RasterFont *Open(std::vector<uint8_t> bytes, const char *family, const std::string &label);
    RasterFont *ClosestFile(const std::string &name, bool bold) const;
    /// file, else installed exact; *source names which, for the log
    RasterFont *Named(const std::string &name, bool bold, const char **source);
    void Resolve(Family &family, int style);

    std::string fallback;
    Installed installed;
    LogSink log;
    std::vector<std::unique_ptr<RasterFont>> fonts;     ///< every font opened
    std::vector<RasterFont *> files;                    ///< opened files, in the caller's order
    RasterFont *fallbackFaces[kStyleCount];             ///< never null after construction
    const char *fallbackSources[kStyleCount];           ///< for the log line
    std::vector<Family> families;                       ///< index = id
};
