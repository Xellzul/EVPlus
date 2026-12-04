/* mapborders.h -- the galaxy map's government borders: the whole galaxy's influence as one image */
#pragma once
#include "painter.h"

class MapView;

/* built for one zoom over all systems; a scroll only moves the image */
class MapBorders {
public:
    MapBorders() = default;
    ~MapBorders() { Drop(); }
    MapBorders(const MapBorders &) = delete;
    MapBorders &operator=(const MapBorders &) = delete;

    void Build(double zoom, double scale);
    void Drop();
    void Draw(UI::Painter &p, const MapView &view) const;

private:
    PlatImage *image = nullptr;
    int cellPixels = 0;         /* a cell's side in device pixels */
    int left = 0;               /* the image's first cell; cell 0 starts at the galaxy's origin */
    int top = 0;
    int width = 0;
    int height = 0;
};
