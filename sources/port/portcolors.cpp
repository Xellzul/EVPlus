/* portcolors.cpp -- the QuickDraw colour globals the port had to supply (0x00575acc .. 0x00575af0, blackRGB). Notes: Research/notes/portcolors.md */
#include "macport.h"

RGBColor blackRGB;

RGBColor *blackColor = &blackRGB;                /* 0x00575acc */

static RGBColor whiteRGB = { 0xff, 0xff, 0xff };   /* 0x00575ad0 */
RGBColor *whiteColor = &whiteRGB;                /* 0x00575ad8 */

RGBColor redRGB = { 0xff, 0, 0 };     /* 0x00575adc */

static RGBColor cyanRGB = { 0, 0xff, 0xff };    /* 0x00575ae8 */
RGBColor *cyanColor = &cyanRGB;                  /* 0x00575af0 */

extern const RGBColor betterRGB = { 0x40, 0xff, 0x40 };
extern const RGBColor worseRGB = { 0xff, 0x40, 0x40 };
