/* scaleddraw.cpp -- pen sizes and copy rects in device pixels (uiscale.h) */
#include <math.h>
#include "uiscale.h"
#include "scaleddraw.h"

namespace Scaled {

int DevicePen(int logical, double scale)
{
    int device = (int)floor(logical * scale + 0.5);

    return device < 1 ? 1 : device;
}

namespace {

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

} // namespace Scaled
