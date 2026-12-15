#pragma once

#include <string_view>

/// locale-free ASCII case folding; bytes >= 0x80 unchanged
namespace AsciiCase {

/// 'A'-'Z' to 'a'-'z'
constexpr unsigned char Lower(unsigned char c) noexcept
{
    return c >= 'A' && c <= 'Z' ? (unsigned char)(c - 'A' + 'a') : c;
}

/// the two names are equal ignoring ASCII case
constexpr bool Same(std::string_view a, std::string_view b) noexcept
{
    if (a.size() != b.size())
        return false;
    for (std::string_view::size_type i = 0; i < a.size(); i++) {
        if (Lower((unsigned char)a[i]) != Lower((unsigned char)b[i]))
            return false;
    }
    return true;
}

}
