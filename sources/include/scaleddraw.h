/* scaleddraw.h -- pen sizes and copy rects in device pixels (uiscale.h) */
#pragma once

#include "macport.h"

namespace Scaled {

/* a pen's logical size in device pixels at a scale, at least one */
int DevicePen(int logical, double scale);
/* a copy's rects in the two pixel maps' device pixels */
void DeviceRects(const PixMap &src, const PixMap &dst, const Rect &srcRect, const Rect &dstRect, Rect &s, Rect &d);

} // namespace Scaled

