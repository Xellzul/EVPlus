/* scaleddraw.h -- the drawing primitives (rects, copies) in logical coordinates, drawn in
   device pixels (uiscale.h); at scale 1 the two are the same. QuickDraw's calls in the port layer use these. */
#pragma once

#include "macport.h"

namespace Scaled {

void FillRect(const Rect &r, const RGBColor &color);
void InvertRect(const Rect &r);

/* a rect in the current port's device pixels */
void InvertDeviceRect(Rect device);

/* a pen's logical size in device pixels at a scale, at least one */
int DevicePen(int logical, double scale);
#if EVPLUS_TEST_PAGES
void PaintOval(const Rect &r, const RGBColor &color);
#endif
/* a copy's rects in the two pixel maps' device pixels */
void DeviceRects(const PixMap &src, const PixMap &dst, const Rect &srcRect, const Rect &dstRect, Rect &s, Rect &d);
void CopyBits(const PixMap &src, const PixMap &dst, const Rect &srcRect, const Rect &dstRect, int mode);

} // namespace Scaled

