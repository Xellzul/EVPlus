/* mapview.cpp -- the galaxy map's transform (mapview.h) */

#include <math.h>
#include <algorithm>
#include "uiscale.h"
#include "mapview.h"

/* no surface is this many pixels across; clamping here keeps sums of coordinates well inside an int */
constexpr double kPixelLimit = 1 << 24;

int SnapToPixel(double value)
{
    return (int)floor(std::min(std::max(value, -kPixelLimit), kPixelLimit) + 0.5);
}

MapView::MapView(const Rect &box, const PixMap &surface, double zoom) : zoom(zoom > 0 ? zoom : 1.0)
{
    UI::Mapping map(surface);
    Rect device = map.DeviceRect(box);

    scaleX = map.ScaleX();
    scaleY = map.ScaleY();
    deviceBox = { device.left, device.top, device.right - device.left, device.bottom - device.top };
    centre.x = map.X(box.left + (box.right - box.left) / 2);
    centre.y = map.Y(box.top + (box.bottom - box.top) / 2);
    origin = centre;
}

void MapView::SetScroll(double h, double v)
{
    origin.x = centre.x + GalaxyX(-h);
    origin.y = centre.y + GalaxyY(-v);
}
