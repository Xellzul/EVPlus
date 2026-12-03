/* mappainter.h -- the galaxy map's drawing, shared by the map dialog and the floating map */
#pragma once
#include "game.h"
#include "painter.h"

/* at or below this zoom (galaxy units per pixel) systems get the big ring and bracket */
constexpr double kMapZoomBigMarks = 0.5;
/* at or below this zoom every explored system is named; above it only the selected one */
constexpr double kMapZoomAllNames = 1.1;

/* nebula pictures come in 7 sizes */
constexpr short kNebulaSizes = 7;

/* galaxy positions to pixels in one map box, at mapScroll and mapZoom as they are when it is made */
// BUG (all versions): callers truncate X and Y to short, which is UB for far-off points
struct MapView {
    explicit MapView(const Rect &box);

    double X(short gx) const { return originH + gx / zoom - scrollH / zoom; }
    double Y(short gy) const { return originV + gy / zoom - scrollV / zoom; }

    Rect box;
    short width;
    short height;
    int originH;        /* box.left + width / 2 */
    int originV;
    short scrollH;
    short scrollV;
    double zoom;
};

/* draws the map into one box; the dialog adds nebulae under Map and the selection and names over it */
class MapPainter {
public:
    MapPainter(UI::Painter &p, const Rect &box) : p(p), view(box) {}

    void Nebulae(UI::Painter &back, bool partial);
    void Map();
    void Selection(short sys);
    void Names();

private:
    void Link(MapScroll from, MapScroll to, const RGBColor &colour, short pen = 1);
    void Route();
    void CurrentLinks();
    void KnownLinks();
    void TargetLink();
    void Systems();
    void CurrentDot();
    void GateArrows();
    void MapNames();

    UI::Painter &p;
    MapView view;
};
