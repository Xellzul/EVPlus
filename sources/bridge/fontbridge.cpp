#include <utility>
#include "bridge/fontbridge.hpp"
#include "engine/text/fonterror.hpp"

FontLibrary *MakeFontLibrary(std::vector<FontFile> files, const std::string &fallback, FontLibrary::Installed installed,
                             std::string &why) noexcept
{
    try {
        return new FontLibrary(std::move(files), fallback, installed);
    } catch (const FontError &error) {
        why = error.what();
        return nullptr;
    }
}
