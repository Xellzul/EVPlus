#include <utility>
#include "bridge/fontbridge.hpp"
#include "engine/text/fonterror.hpp"
#include "engine/text/fontraster.hpp"

RasterFont *OpenFont(std::vector<uint8_t> bytes, const char *family, std::string &why) noexcept
{
    try {
        return new RasterFont(std::move(bytes), family);
    } catch (const FontError &error) {
        why = error.what();
        return nullptr;
    }
}
