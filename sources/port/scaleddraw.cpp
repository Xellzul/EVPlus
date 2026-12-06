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

namespace {

/* the pixel map as an unscaled one of its device pixels, for the original blitters */
PixMap DeviceView(const PixMap &pix)
{
    PixMap view = pix;

    SetRect(&view.bounds, 0, 0, pix.width, pix.height);
    return view;
}

int Width(const Rect &r) { return r.right - r.left; }
int Height(const Rect &r) { return r.bottom - r.top; }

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
    ::CopyBits((BitMapPtr)&from, (BitMapPtr)&to, &s, &d, mode, NULL);
}

} // namespace Scaled
