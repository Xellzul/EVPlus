/* mapview.h -- the galaxy map's one transform: galaxy positions to a surface's device pixels */
#pragma once
#include "game.h"
#include "platform.h"

/* a point in a surface's device pixels */
struct DevicePoint {
    int x;
    int y;
};

/* a value to the nearest whole pixel, kept to a range every device coordinate fits */
int SnapToPixel(double value);

/* one map box at one zoom: the origin (the galaxy's 0, 0) and each system's offset from it are whole device pixels, so
   a scroll moves every system alike and all that is drawn at a system shares its anchor */
class MapView {
public:
    MapView() = default;
    /* box in the surface's logical pixels; zoom in galaxy units per logical pixel */
    MapView(const Rect &box, const PixMap &surface, double zoom);

    /* puts galaxy point (h, v) in the box's middle */
    void SetScroll(double h, double v);
    /* the galaxy point now in the box's middle */
    double ScrollH() const { return (centre.x - origin.x) * zoom / scaleX; }
    double ScrollV() const { return (centre.y - origin.y) * zoom / scaleY; }
    /* where the galaxy's (0, 0) lies; a drag moves it by the mouse's device pixels */
    DevicePoint Origin() const { return origin; }
    void SetOrigin(DevicePoint to) { origin = to; }

    /* a galaxy position's anchor: the origin plus its whole-pixel offset */
    DevicePoint At(MapScroll pos) const { return { origin.x + GalaxyX(pos.h), origin.y + GalaxyY(pos.v) }; }
    /* a galaxy length in device pixels */
    int GalaxyX(double length) const { return SnapToPixel(length / zoom * scaleX); }
    int GalaxyY(double length) const { return SnapToPixel(length / zoom * scaleY); }
    /* a logical offset from an anchor in device pixels: as far to one side as to the other */
    int OffsetX(double offset) const { return Mirrored(offset * scaleX); }
    int OffsetY(double offset) const { return Mirrored(offset * scaleY); }

    double Zoom() const { return zoom; }
    double ScaleX() const { return scaleX; }
    double ScaleY() const { return scaleY; }
    const PlatRect &DeviceBox() const { return deviceBox; }

private:
    static int Mirrored(double value) { return value < 0 ? -SnapToPixel(-value) : SnapToPixel(value); }

    double zoom = 1.0;
    double scaleX = 1.0;        /* device pixels per logical pixel */
    double scaleY = 1.0;
    PlatRect deviceBox = {};
    DevicePoint centre = {};    /* the box's middle */
    DevicePoint origin = {};
};
