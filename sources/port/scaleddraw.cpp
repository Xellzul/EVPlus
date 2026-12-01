/* scaleddraw.cpp -- the drawing primitives on a scaled pixel map: logical coordinates mapped to device pixels
   (uiscale.h), then drawn as the original primitives draw. */
#include <math.h>
#include "pixel.h"
#include "uiscale.h"
#include "scaleddraw.h"

namespace Scaled {

namespace {

/* a device rect cut to the pixel map; false when nothing is left */
bool ClipToPixels(const PixMap &pix, Rect &device)
{
    if (device.left < 0)
        device.left = 0;
    if (device.top < 0)
        device.top = 0;
    if (device.right > pix.width)
        device.right = (short)pix.width;
    if (device.bottom > pix.height)
        device.bottom = (short)pix.height;
    return device.left < device.right && device.top < device.bottom;
}

void FillDevice(const PixMap &pix, Rect device, unsigned short pixel)
{
    if (pix.pixelSize != 16 || !ClipToPixels(pix, device))
        return;
    for (int y = device.top; y < device.bottom; y++) {
        unsigned short *row = Pixel::Row(pix, y);
        for (int x = device.left; x < device.right; x++)
            row[x] = pixel;
    }
}

} // namespace

int DevicePen(int logical, double scale)
{
    int device = (int)floor(logical * scale + 0.5);

    return device < 1 ? 1 : device;
}

void FillRect(const Rect &r, const RGBColor &color)
{
    const PixMap &pix = CurrentGrafPort->pix;

    FillDevice(pix, UI::Mapping(pix).DeviceRect(r), Pixel::FromColor(color));
}

void InvertRect(const Rect &r)
{
    InvertDeviceRect(UI::Mapping(CurrentGrafPort->pix).DeviceRect(r));
}

void InvertDeviceRect(Rect device)
{
    const PixMap &pix = CurrentGrafPort->pix;

    if (pix.pixelSize != 16 || !ClipToPixels(pix, device))
        return;
    for (int y = device.top; y < device.bottom; y++) {
        unsigned short *row = Pixel::Row(pix, y);
        for (int x = device.left; x < device.right; x++)
            row[x] = (unsigned short)(~row[x] & 0x7fff);
    }
}

#if EVPLUS_TEST_PAGES
namespace {

void PlotDevice(const PixMap &pix, int x, int y, unsigned short pixel)
{
    if (pix.pixelSize == 16 && x >= 0 && y >= 0 && x < pix.width && y < pix.height)
        Pixel::Row(pix, y)[x] = pixel;
}

/* the original's circle: centred in the rect, its radius half the rect's height */
struct Circle {
    double cx;
    double cy;
    double radius;
};

Circle DeviceCircle(const Rect &r)
{
    UI::Mapping map(CurrentGrafPort->pix);
    Rect d = map.DeviceRect(r);

    return { (d.left + d.right) / 2.0, (d.top + d.bottom) / 2.0, (d.bottom - d.top) / 2.0 };
}

/* the pixels whose centres lie within the circle */
void DrawCircle(const Circle &c, const RGBColor &color)
{
    const PixMap &pix = CurrentGrafPort->pix;
    unsigned short pixel = Pixel::FromColor(color);

    for (int y = (int)floor(c.cy - c.radius); y <= (int)ceil(c.cy + c.radius); y++) {
        for (int x = (int)floor(c.cx - c.radius); x <= (int)ceil(c.cx + c.radius); x++) {
            double dx = x + 0.5 - c.cx;
            double dy = y + 0.5 - c.cy;
            double d2 = dx * dx + dy * dy;
            if (d2 <= c.radius * c.radius)
                PlotDevice(pix, x, y, pixel);
        }
    }
}

} // namespace

// FUNCTION: EVNOVA 0x004bb260
void PaintOval(const Rect &r, const RGBColor &color)
{
    DrawCircle(DeviceCircle(r), color);
}
#endif

namespace {

constexpr int kModeCopy = 0;
constexpr int kModeOr = 1;

/* the pixel map as an unscaled one of its device pixels, for the original blitters */
PixMap DeviceView(const PixMap &pix)
{
    PixMap view = pix;

    SetRect(&view.bounds, 0, 0, pix.width, pix.height);
    return view;
}

int Width(const Rect &r) { return r.right - r.left; }
int Height(const Rect &r) { return r.bottom - r.top; }

/* srcOr from an 8-bit icon to 16-bit, stretched to the nearest pixel (sharp, as small icons should be);
   colour 0 is left out */
void StretchOr8(const PixMap &src, const PixMap &dst, const Rect &s, Rect d)
{
    Rect full = d;

    if (src.pixelSize != 8 || dst.pixelSize != 16 || !ClipToPixels(dst, d))
        return;
    for (int y = d.top; y < d.bottom; y++) {
        int sy = s.top + (y - full.top) * Height(s) / Height(full);
        const unsigned char *in = (const unsigned char *)src.baseAddr + (size_t)sy * src.rowBytes;
        unsigned short *out = Pixel::Row(dst, y);
        for (int x = d.left; x < d.right; x++) {
            unsigned idx = in[s.left + (x - full.left) * Width(s) / Width(full)];
            if (idx == 0)
                continue;
            const unsigned char *rgb = src.ctab + idx * 3;
            out[x] = Pixel::From8(rgb[0], rgb[1], rgb[2]);
        }
    }
}

/* two scales close enough to be one rounded differently */
bool SameScale(double a, double b)
{
    return fabs(a / b - 1.0) < 0.01;
}

} // namespace

/* The device rects of a copy. When both sides have the same scale and the copy the same logical size, it is
   only moved: the destination keeps its rect and the source is taken at the same device size, so nothing is
   resampled. */
void DeviceRects(const PixMap &src, const PixMap &dst, const Rect &srcRect, const Rect &dstRect, Rect &s, Rect &d)
{
    UI::Mapping from(src);
    UI::Mapping to(dst);

    s = from.DeviceRect(srcRect);
    d = to.DeviceRect(dstRect);
    if (Width(srcRect) != Width(dstRect) || Height(srcRect) != Height(dstRect)
        || !SameScale(from.ScaleX(), to.ScaleX()) || !SameScale(from.ScaleY(), to.ScaleY()))
        return;
    s.right = (short)(s.left + Width(d));
    s.bottom = (short)(s.top + Height(d));
    if (s.right > src.width)
        OffsetRect(&s, src.width - s.right, 0);
    if (s.bottom > src.height)
        OffsetRect(&s, 0, src.height - s.bottom);
}

void CopyBits(const PixMap &src, const PixMap &dst, const Rect &srcRect, const Rect &dstRect, int mode)
{
    PixMap from = DeviceView(src);
    PixMap to = DeviceView(dst);
    Rect s;
    Rect d;

    DeviceRects(src, dst, srcRect, dstRect, s, d);
    bool stretched = Width(s) != Width(d) || Height(s) != Height(d);
    if (!stretched || mode == kModeCopy) {
        ::CopyBits((BitMapPtr)&from, (BitMapPtr)&to, &s, &d, mode, NULL);
        return;
    }
    if (mode == kModeOr) {
        StretchOr8(from, to, s, d);
        return;
    }
    /* a blend mode: the source stretched into a scratch page first, then blended at the same size */
    CGrafPtr scratch;
    Rect area;
    SetRect(&area, 0, 0, Width(d), Height(d));
    if (NewGWorld(&scratch, 16, &area, NULL) != 0)
        return;
    ::CopyBits((BitMapPtr)&from, (BitMapPtr)&scratch->pix, &s, &area, kModeCopy, NULL);
    ::CopyBits((BitMapPtr)&scratch->pix, (BitMapPtr)&to, &area, &d, mode, NULL);
    DisposeGWorld(scratch);
}

} // namespace Scaled
