/* imagecicn.cpp -- BurgerLib's ImageParseCicn (win 0x004d2bd0), the cicn decoder GetCIcon feeds a raw resource. Notes: Research/notes/imagecicn.md */
/* Image_t is pinned by vendor-obsolete/burgerlib/Burger_2004_period.h: ImagePtr +0, PalettePtr
   +4, AlphaPtr +8, Width +0xc, Height +0x10, RowBytes +0x14, DataType +0x18. Index 0's
   colour is relocated to a free slot so 0 can mean black/transparent. */


#include "burger.h"
#include "bytespan.h"

#include <limits.h>

#define kCicnHeaderSize     0x52        /* the PixMap, the mask and bitmap BitMaps, the icon data handle */
#define kCicnMaskRowBytes   0x36
#define kCicnBitmapRowBytes 0x44
#define kCicnRowBytesMask   0x1fff

/* endianswap.h's SwapEndianShort, unsigned */
static __inline unsigned short SwapUShort(const unsigned short *p)
{
    unsigned short t;

    t = *p;
    t = __builtin_bswap16(t);
    return t;
}

/* the mask, the colour table and the pixel rows the decoder reads lie inside the resource */
static bool CicnFits(const Word8 *InputPtr, Word32 Size, uint64_t Width, uint64_t Height, int32_t Depth,
                     int32_t RowFlags)
{
    uint64_t maskRB = SwapUShort((const unsigned short *)(InputPtr + kCicnMaskRowBytes));
    uint64_t bmapRB = SwapUShort((const unsigned short *)(InputPtr + kCicnBitmapRowBytes));
    uint64_t maskEnd = kCicnHeaderSize + (Height - 1) * (maskRB & kCicnRowBytesMask) + Width / 8 + 1;
    uint64_t ctab = kCicnHeaderSize + (maskRB + bmapRB) * Height;
    uint64_t colors;
    uint64_t pixelBytes;

    if (Width * Height > UINT32_MAX || maskEnd > Size || !BytesFit(Size, ctab, kCtabHeaderSize))
        return false;
    colors = (uint64_t)SwapUShort((const unsigned short *)(InputPtr + ctab + kCtabSizeOffset)) + 1;
    pixelBytes = (Height - 1) * (RowFlags & kCicnRowBytesMask) + (Width * Depth + 7) / 8;
    return BytesFit(Size, ctab + kCtabHeaderSize, colors * kCtabEntrySize + pixelBytes);
}

// FUNCTION: EVNOVA 0x004d2bd0
int ImageParseCicn(Image_t *Output, const Word8 *InputPtr, Word32 Size)
{
    Word8 *WorkPtr;       /* walks the resource: header, mask, bitmap, color table */
    Word8 *dst;
    Word16 *sp;
    Word8 *maskRBPtr;     /* &iconMask.rowBytes */
    Word8 *maskPtr;       /* the 1-bit mask data */
    Word8 used[256];
    int32_t depth;
    Word8 *DataPtr;       /* walks the color table, then the pixels */
    int32_t rowFlags;
    Word8 *bmapRBPtr;
    int32_t y;
    Word count;

    WorkPtr = (Word8 *)InputPtr;
    memset(Output, 0, sizeof(Image_t));
    if (Size < kCicnHeaderSize) {
        NonFatal("Cicn header cut short\n");
        return 1;
    }
    sp = (Word16 *)WorkPtr;
    Output->Width = (short)SwapUShort(sp + 6)
                  - (short)SwapUShort(sp + 4);
    Output->Height = (short)SwapUShort(sp + 5)
                   - (short)SwapUShort(sp + 3);
    rowFlags = SwapUShort(sp + 2);
    if (sp[7] != 0 || sp[8] != 0
        || (rowFlags & 0xe000) != 0x8000) {
        NonFatal("Invalid / unsupported cicn header header\n");
        ImageDestroy(Output);
        return 1;
    }
    depth = (short)SwapUShort(sp + 0x10);
    if (!(depth == 1 || depth == 2 || depth == 4 || depth == 8)) {
        NonFatal("Cicn's must be 2, 4 or 8 bits per pixel!\n");
        ImageDestroy(Output);
        return 1;
    }
    Output->DataType = IMAGE8_PAL;
    Output->RowBytes = Output->Width;
    if (Output->Width == 0) {
        NonFatal("Width can't be zero.");
        ImageDestroy(Output);
        return 1;
    }
    if (Output->Height == 0) {
        NonFatal("Height can't be zero.");
        ImageDestroy(Output);
        return 1;
    }
    if (Output->Width > SHRT_MAX || Output->Height > SHRT_MAX) {
        NonFatal("Cicn bounds out of range\n");
        ImageDestroy(Output);
        return 1;
    }
    if (!CicnFits(InputPtr, Size, Output->Width, Output->Height, depth, rowFlags)) {
        NonFatal("Cicn data cut short\n");
        ImageDestroy(Output);
        return 1;
    }
    dst = (Word8 *)AllocAPointer(Output->Width * Output->Height);
    if (dst == 0) {
        ImageDestroy(Output);
        return 1;
    }
    Output->ImagePtr = dst;
    maskRBPtr = WorkPtr + 0x36;
    bmapRBPtr = WorkPtr + 0x44;
    WorkPtr += 0x52;
    maskPtr = WorkPtr;
    WorkPtr += SwapUShort((Word16 *)maskRBPtr) * Output->Height;
    WorkPtr += SwapUShort((Word16 *)bmapRBPtr) * Output->Height;
    memset(used, 0, 0x100);
    used[0] = 0xff;
    count = SwapUShort((Word16 *)(WorkPtr + 6)) + 1;
    {
        Word8 *pal;

        pal = (Word8 *)AllocAPointerClear(0x300);
        if (pal == 0) {
            ImageDestroy(Output);
            return 1;
        }
        Output->PalettePtr = pal;
        DataPtr = WorkPtr + 8;
        do {
            Word index;
            Word8 *dp;

            index = SwapUShort((Word16 *)DataPtr);
            if (index < 0x100) {
                used[index] = index;
                dp = pal + index * 3;
                dp[0] = DataPtr[2];
                dp[1] = DataPtr[4];
                dp[2] = DataPtr[6];
            }
            DataPtr += 8;
        } while (--count);
    }
    y = Output->Height;
    dst = Output->ImagePtr;
    if (depth == 8) {
        int32_t rb;

        rb = rowFlags & 0x1fff;
        do {
            memcpy(dst, DataPtr, Output->Width);
            dst += Output->Width;
            DataPtr += rb;
        } while (--y);
    } else if (depth == 4) {
        int32_t rb;

        rb = rowFlags & 0x1fff;
        do {
            int32_t x;
            Word8 *src;

            x = Output->Width;
            src = DataPtr;
            do {
                Word c;

                c = *src++;
                *dst++ = (c >> 4);
                if (--x == 0)
                    break;
                *dst++ = (c & 0xf);
            } while (--x);
            DataPtr += rb;
        } while (--y);
    } else if (depth == 2) {
        int32_t rb;

        rb = rowFlags & 0x1fff;
        do {
            int32_t x;
            Word8 *src;

            x = Output->Width;
            src = DataPtr;
            do {
                Word c;

                c = *src++;
                *dst++ = (c >> 6);
                if (--x == 0)
                    break;
                *dst++ = ((c >> 4) & 3);
                if (--x == 0)
                    break;
                *dst++ = ((c >> 2) & 3);
                if (--x == 0)
                    break;
                *dst++ = (c & 3);
            } while (--x);
            DataPtr += rb;
        } while (--y);
    } else if (depth == 1) {
        int32_t rb;

        rb = rowFlags & 0x1fff;
        do {
            int32_t x;
            Word8 *src;

            x = Output->Width;
            src = DataPtr;
            do {
                Word c;

                c = *src++;
                *dst++ = ((c >> 7) & 1);
                if (--x == 0)
                    break;
                *dst++ = ((c >> 6) & 1);
                if (--x == 0)
                    break;
                *dst++ = ((c >> 5) & 1);
                if (--x == 0)
                    break;
                *dst++ = ((c >> 4) & 1);
                if (--x == 0)
                    break;
                *dst++ = ((c >> 3) & 1);
                if (--x == 0)
                    break;
                *dst++ = ((c >> 2) & 1);
                if (--x == 0)
                    break;
                *dst++ = ((c >> 1) & 1);
                if (--x == 0)
                    break;
                *dst++ = (c & 1);
            } while (--x);
            DataPtr += rb;
        } while (--y);
    }
    if (used[0] != 0xff) {
        Word8 *pal;
        Word i;

        pal = Output->PalettePtr;
        i = 1;
        do {
            if (i != used[i]) {
                Word8 *dp;

                used[0] = i;
                dp = pal + i * 3;
                dp[0] = pal[0];
                dp[1] = pal[1];
                dp[2] = pal[2];
                break;
            }
        } while (++i < 0xff);
        /* BUG: the scan stops at 0xff, so this never runs and a full palette loses index 0's colour */
        if (i >= 0x100)
            used[0] = PaletteFindColorIndex(pal + 3, pal[0], pal[1],
                                            pal[2], 0xfe) + 1;
        pal[0] = 0;
        pal[1] = 0;
        pal[2] = 0;
        ImageRemapIndexed(Output, used);
    }
    {
        int32_t rb;
        Word c;
        int32_t row;
        int32_t x;
        Word bit;
        Word8 *src;

        rb = SwapUShort((Word16 *)maskRBPtr) & 0x1fff;
        row = Output->Height;
        dst = Output->ImagePtr;
        do {
            x = Output->Width;
            src = maskPtr;
            bit = 0x80;
            c = *src++;
            do {
                if (!(c & bit))
                    *dst = 0;
                bit >>= 1;
                if (bit == 0) {
                    bit = 0x80;
                    c = *src++;
                }
                dst++;
            } while (--x);
            maskPtr += rb;
        } while (--row);
    }
    return 0;
}
