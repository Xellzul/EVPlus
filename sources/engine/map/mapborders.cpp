/* mapborders.cpp -- the map's government borders: each system's influence laid into a grid over the galaxy */

#include <math.h>
#include <stdint.h>
#include <algorithm>
#include <vector>
#include "game.h"
#include "gameutil.h"
#include "stellar.h"
#include "canvas.h"
#include "mapborders.h"
#include "mapview.h"

namespace {

/* how many govts a cell remembers */
constexpr int kSlots = 4;
/* a cell's side in logical pixels; radii and levels are counted in such cells */
constexpr double kFullCell = 2.0;
/* a system's reach in full cells: a part that shrinks with the zoom, and a fixed margin */
constexpr double kReach = 22.0;
constexpr int kReachMargin = 12;
constexpr double kMinorReach = 11.0;
constexpr int kMinorReachMargin = 9;
/* how fast the level rises toward the system */
constexpr double kFalloff = 0.2;
constexpr double kMinorFalloff = 0.4;
constexpr int kMaxLevel = 255;
/* a govt's colour at level v is rgb * v / this: half brightness at most */
constexpr uint32_t kColourDivisor = 512;
constexpr uint32_t kOpaque = 0xff000000u;
/* a larger grid gets larger cells */
constexpr size_t kMaxCells = 4000000;

/* a cell's strongest govts and their levels; level 0 = a free slot */
struct Cell {
    unsigned char owner[kSlots];
    unsigned char value[kSlots];
};

/* one system's part in the grid */
struct Source {
    int x;                      /* its cell */
    int y;
    int radius;                 /* in full cells */
    int reach;                  /* in cells */
    double falloff;
    unsigned char govt;
};

/* the cells around every source */
struct Grid {
    double zoom;
    double cellSize;            /* a cell's side in logical pixels */
    int left;
    int top;
    int width;
    int height;
    std::vector<Cell> cells;
};

/* the system's govt colours the map around it */
bool HasInfluence(short sys)
{
    const SystRecord &system = systemData[sys];

    return system.loaded != 0 && system.known != 0 && system.exploreLevel > 0 && system.govt != -1
        && (govtData[system.govt].flags2 & kGovtNoInfluence) == 0 && SystemIsInhabited(sys) != 0;
}

/* the cell a galaxy coordinate lies in */
int CellOf(short pos, const Grid &grid)
{
    return (int)floor(pos / grid.zoom / grid.cellSize);
}

Source SourceOf(short sys, const Grid &grid)
{
    const SystRecord &system = systemData[sys];
    bool minor = (govtData[system.govt].flags2 & kGovtMinor) != 0;
    Source source;

    source.x = CellOf(system.pos.h, grid);
    source.y = CellOf(system.pos.v, grid);
    source.radius = minor ? RoundD(kMinorReach / grid.zoom) + kMinorReachMargin
                          : RoundD(kReach / grid.zoom) + kReachMargin;
    source.reach = (int)ceil(source.radius * kFullCell / grid.cellSize);
    source.falloff = minor ? kMinorFalloff : kFalloff;
    source.govt = (unsigned char)system.govt;
    return source;
}

/* the grid sized around every source's reach */
void Bound(Grid &grid, const std::vector<Source> &sources)
{
    int right = sources[0].x + sources[0].reach;
    int bottom = sources[0].y + sources[0].reach;

    grid.left = sources[0].x - sources[0].reach;
    grid.top = sources[0].y - sources[0].reach;
    for (const Source &source : sources) {
        grid.left = std::min(grid.left, source.x - source.reach);
        grid.top = std::min(grid.top, source.y - source.reach);
        right = std::max(right, source.x + source.reach);
        bottom = std::max(bottom, source.y + source.reach);
    }
    grid.width = right - grid.left + 1;
    grid.height = bottom - grid.top + 1;
}

/* a govt's level into a cell: an ally's slot keeps the stronger of the two, else a free slot takes it */
void Claim(Cell &cell, unsigned char govt, unsigned char level, const unsigned char *allied)
{
    for (int k = 0; k < kSlots; k++) {
        if (cell.value[k] != 0 && allied[cell.owner[k]] != 0) {
            if (level > cell.value[k]) {
                cell.owner[k] = govt;
                cell.value[k] = level;
            }
            return;
        }
    }
    for (int k = 0; k < kSlots; k++) {
        if (cell.value[k] == 0) {
            cell.owner[k] = govt;
            cell.value[k] = level;
            return;
        }
    }
    // BUG (all versions): a full cell gives its weakest slot to the newcomer even when that one is weaker
    int weakest = 0;
    for (int k = 1; k < kSlots; k++) {
        if (cell.value[k] < cell.value[weakest])
            weakest = k;
    }
    cell.owner[weakest] = govt;
    cell.value[weakest] = level;
}

/* one system's levels into the cells within its radius, distances counted in full cells */
void Add(Grid &grid, const Source &from, const unsigned char *allied)
{
    double step = grid.cellSize / kFullCell;
    int32_t r2 = from.radius * from.radius;

    for (int gy = from.y - from.reach; gy <= from.y + from.reach; gy++) {
        Cell *row = &grid.cells[(size_t)(gy - grid.top) * grid.width];
        double dy = (gy - from.y) * step;
        for (int gx = from.x - from.reach; gx <= from.x + from.reach; gx++) {
            double dx = (gx - from.x) * step;
            double d2 = dx * dx + dy * dy;
            if (d2 > r2)
                continue;
            int level = (int)((r2 - d2) * from.falloff * grid.zoom);
            level = std::min(std::max(level, 1), kMaxLevel);
            Claim(row[gx - grid.left], from.govt, (unsigned char)level, allied);
        }
    }
}

/* a cell shows its strongest govt, the first of equals; one whose first slot is free shows nothing */
uint32_t Colour(const Cell &cell)
{
    if (cell.value[0] == 0)
        return 0;
    int best = 0;
    for (int k = 1; k < kSlots; k++) {
        if (cell.value[k] > cell.value[best])
            best = k;
    }
    const RGBColor &rgb = govtData[cell.owner[best]].rgb;
    uint32_t v = cell.value[best];
    return kOpaque | (v * rgb.red / kColourDivisor) << 16 | (v * rgb.green / kColourDivisor) << 8
           | (v * rgb.blue / kColourDivisor);
}

/* every known system's influence laid into the grid; false = no system has any */
bool Fill(Grid &grid)
{
    /* each index as its group's active member, in index order, so a co-located group is added once per member */
    std::vector<short> systems;
    bool present[kMaxGovts] = {};
    for (short i = 0; i < kMaxSystems; i++) {
        short sys = FindActiveCoLocatedSystem(i);
        if (sys != -1 && HasInfluence(sys)) {
            systems.push_back(sys);
            present[systemData[sys].govt] = true;
        }
    }
    if (systems.empty())
        return false;

    /* cells doubled until the grid fits an image */
    std::vector<Source> sources(systems.size());
    int largest = PlatMaxTextureSize();
    for (;;) {
        for (size_t i = 0; i < systems.size(); i++)
            sources[i] = SourceOf(systems[i], grid);
        Bound(grid, sources);
        bool fits = (size_t)grid.width * grid.height <= kMaxCells
                    && (largest <= 0 || (grid.width <= largest && grid.height <= largest));
        if (fits)
            break;
        grid.cellSize *= 2;
    }

    /* which govts share a slot */
    std::vector<unsigned char> allies((size_t)kMaxGovts * kMaxGovts);
    for (int a = 0; a < kMaxGovts; a++) {
        for (int b = 0; present[a] && b < kMaxGovts; b++) {
            if (present[b])
                allies[(size_t)a * kMaxGovts + b] = GovtAllies((short)a, (short)b) != 0;
        }
    }

    grid.cells.assign((size_t)grid.width * grid.height, Cell());
    for (const Source &source : sources)
        Add(grid, source, &allies[(size_t)source.govt * kMaxGovts]);
    return true;
}

} // namespace

void MapBorders::Drop()
{
    if (image == nullptr)
        return;
    /* draws that wait to show the image go out first */
    UI::Canvas::FlushAll();
    PlatImageDestroy(image);
    image = nullptr;
}

/* the borders of every known system for one zoom; a cell is a whole number of device pixels by the horizontal scale,
   used for both sides since the vertical one is under a pixel off across the galaxy */
void MapBorders::Build(double zoom, double scale)
{
    Grid grid;

    Drop();
    grid.zoom = zoom;
    int side = std::max(SnapToPixel(kFullCell * scale), 1);
    grid.cellSize = side / scale;
    if (!Fill(grid))
        return;
    std::vector<uint32_t> pixels(grid.cells.size());
    for (size_t i = 0; i < pixels.size(); i++)
        pixels[i] = Colour(grid.cells[i]);
    image = PlatImageCreate32(grid.width, grid.height, pixels.data(), grid.width * (int)sizeof(uint32_t));
    cellPixels = SnapToPixel(grid.cellSize * scale);
    left = grid.left;
    top = grid.top;
    width = grid.width;
    height = grid.height;
}

/* the image where the view shows its part of the galaxy, every cell the same whole number of device pixels */
void MapBorders::Draw(UI::Painter &p, const MapView &view) const
{
    if (image == nullptr)
        return;
    DevicePoint origin = view.Origin();
    p.ImageDevice(image, (float)(origin.x + left * cellPixels), (float)(origin.y + top * cellPixels),
                  (float)(width * cellPixels), (float)(height * cellPixels), UI::Blit::Over);
}
