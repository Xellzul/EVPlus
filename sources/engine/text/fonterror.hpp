#pragma once

#include <stdexcept>
#include <string>

/// thrown by RasterFont when a font cannot be opened, by FontLibrary when its fallback family has no font
class FontError : public std::runtime_error {
public:
    explicit FontError(const std::string &why) : std::runtime_error(why) {}
};
