/* mappainter.h -- the galaxy map's drawing, shared by the map dialog and the floating map */
#pragma once
#include "game.h"
#include "painter.h"
#include "mapview.h"

/* at or below this zoom (galaxy units per pixel) systems get the big ring and bracket */
constexpr double kMapZoomBigMarks = 0.5;
/* at or below this zoom every explored system is named; above it only the selected one */
constexpr double kMapZoomAllNames = 1.1;

/* nebula pictures come in 7 sizes */
constexpr short kNebulaSizes = 7;

/* draws the map in a view's device pixels; callers add nebulae under Map and the selection and Names over it */
class MapPainter {
public:
    MapPainter(UI::Painter &p, const MapView &view) : p(p), view(view) {}

    void Nebulae();
    void Map();
    void Selection(short sys);
    void Names();

private:
    void Link(MapScroll from, MapScroll to, const RGBColor &colour, int pen);
    void Line(float x0, float y0, float x1, float y1, const RGBColor &colour, int pen);
    short TargetedSlot() const;
    void Route();
    void CurrentLinks();
    void KnownLinks();
    void TargetLink();
    void Systems();
    void CurrentDot();
    void GateArrows();
    void Name(short sys, const std::string &name);
    int Pen(short logical) const;
    int RoutePen() const;

    UI::Painter &p;
    const MapView &view;
};
