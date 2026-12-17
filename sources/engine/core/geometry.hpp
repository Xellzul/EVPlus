#pragma once

#include <algorithm>
#include <type_traits>

namespace Geom {

/// a pixel position
struct Point {
    int x = 0;
    int y = 0;
};

/// half-open: right and bottom are outside
/// keep edges and offsets within half the int range; larger values overflow
struct Rect {
    int left = 0;
    int top = 0;
    int right = 0;
    int bottom = 0;

    constexpr int Width() const noexcept { return right - left; }      ///< negative when inverted
    constexpr int Height() const noexcept { return bottom - top; }     ///< negative when inverted
    constexpr bool IsEmpty() const noexcept { return right <= left || bottom <= top; }

    constexpr bool Contains(Point p) const noexcept
    {
        return left <= p.x && p.x < right && top <= p.y && p.y < bottom;
    }

    [[nodiscard]] constexpr Rect Moved(int dx, int dy) const noexcept
    {
        return Rect{left + dx, top + dy, right + dx, bottom + dy};
    }

    /// edges moved inwards; negative grows; may invert
    [[nodiscard]] constexpr Rect Inset(int dx, int dy) const noexcept
    {
        return Rect{left + dx, top + dy, right - dx, bottom - dy};
    }

    /// Rect{} when the overlap is empty
    [[nodiscard]] constexpr Rect Intersection(const Rect &other) const noexcept
    {
        const Rect common{std::max(left, other.left), std::max(top, other.top), std::min(right, other.right),
                          std::min(bottom, other.bottom)};
        return common.IsEmpty() ? Rect{} : common;
    }
};

static_assert(std::is_trivially_copyable_v<Rect>);

constexpr bool operator==(const Rect &a, const Rect &b) noexcept
{
    return a.left == b.left && a.top == b.top && a.right == b.right && a.bottom == b.bottom;
}

constexpr bool operator!=(const Rect &a, const Rect &b) noexcept
{
    return !(a == b);
}

}
