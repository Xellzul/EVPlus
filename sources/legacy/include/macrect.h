/* macrect.h -- the Mac Rect (top, left, bottom, right in shorts) to and from the engine's Geom::Rect */
#pragma once
#include "engine/core/geometry.hpp"
#include "gametypes.h"

constexpr Geom::Rect FromMac(const Rect &r)
{
    return Geom::Rect{ r.left, r.top, r.right, r.bottom };
}

/* edges wrap to 16 bits */
constexpr Rect ToMac(const Geom::Rect &r)
{
    return Rect{ (short)r.top, (short)r.left, (short)r.bottom, (short)r.right };
}

static_assert(FromMac(Rect{ 1, 2, 3, 4 }) == Geom::Rect{ 2, 1, 4, 3 }, "FromMac field order");
static_assert(ToMac(Geom::Rect{ 1, 2, 3, 4 }).left == 1 && ToMac(Geom::Rect{ 1, 2, 3, 4 }).top == 2 &&
              ToMac(Geom::Rect{ 1, 2, 3, 4 }).right == 3 && ToMac(Geom::Rect{ 1, 2, 3, 4 }).bottom == 4,
              "ToMac field order");
