#pragma once

#include <stdexcept>
#include <string>

/// thrown by RasterFont when a font cannot be opened
class FontError : public std::runtime_error {
public:
    FontError(const std::string &why, int freeTypeError) : std::runtime_error(why), code(freeTypeError) {}

    int Code() const noexcept { return code; }

private:
    int code;                               ///< FreeType error, 0 = none
};
