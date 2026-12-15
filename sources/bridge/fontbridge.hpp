// RasterFont for legacy code built without exceptions
#pragma once

#include <cstdint>
#include <string>
#include <vector>

class RasterFont;

/// the caller owns the font; catches FontError: nullptr, with the message in `why`
RasterFont *OpenFont(std::vector<uint8_t> bytes, const char *family, std::string &why) noexcept;
