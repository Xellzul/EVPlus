/* qdpictures.cpp -- PICT, cicn and ppat: loading (the ppat decoder) and drawing */
#include "pixel.h"
#include "burger.h"
#include "unaligned.h"
#include "bytespan.h"
#include "platform.h"

#include <limits.h>
#include <stdio.h>
#include <string.h>

void (*gArtGone)(const Image_t *art);

/* one debug log line for the first picture of a kind that does not decode */
static void LogBadPicture(int *said, const char *kind, int id)
{
    char msg[80];

    if (*said != 0)
        return;
    snprintf(msg, sizeof msg, "picture: %s %d is damaged or unsupported and is not shown", kind, id);
    PlatDebugLogOnce(said, msg);
}

/* a decoded size the Rect calls can hold */
static bool FitsRect(const Image_t *img)
{
    return img->Width <= SHRT_MAX && img->Height <= SHRT_MAX;
}

// FUNCTION: EVNOVA 0x004b8ed0
PicHandle LoadPictResource(int picID)
{
    char **h;
    PicHandle img;
    int32_t err;

    h = GetResource(kPictType, picID);
    if (h != NULL) {
        img = (Image_t *)AllocAPointer(sizeof(Image_t));
        LockAHandle(h);
        err = ImageParsePict(img, (unsigned char *)*h);
        ReleaseResource(h);
        if (err == 0 && !FitsRect(img)) {
            ImageDestroy(img);
            err = 1;
        }
        if (err != 0) {
            static int said;

            LogBadPicture(&said, "PICT", picID);
            DeallocAPointer(img);
            return NULL;
        }
        return img;
    }
    return NULL;
}

// FUNCTION: EVNOVA 0x004b9050
// FUNCTION: EVNOVA 0x004b9060
PicHandle GetPicture(int picID)
{
    return LoadPictResource(picID);
}

/* fills a PixMap from a decoded picture, as a CopyBits source */
static void ImageAsPixMap(PixMap *pm, const Image_t *im)
{
    SetRect(&pm->bounds, 0, 0, im->Width, im->Height);
    pm->pixelSize = (im->DataType + 7) & ~7;
    pm->baseAddr = im->ImagePtr;
    pm->ctab = im->PalettePtr;
    pm->width = im->Width;
    pm->height = im->Height;
    pm->rowBytes = im->RowBytes;
}

/*
 * Blits a decoded picture straight into the current port. Name invented - the
 * mac has no twin, since on that side the caller would have had a real PixMap
 * already.
 */
// FUNCTION: EVNOVA 0x004b9070
void DrawPicHandle(PicHandle pic, Rect *dstRect)
{
    PixMap src;

    if (pic == NULL || dstRect == NULL)
        return;
    if (CurrentGrafPort == NULL)
        return;

    ImageAsPixMap(&src, pic);
    CopyBits((BitMapPtr)&src, GetPortBitMapForCopyBits(CurrentGrafPort),
             &src.bounds, dstRect, 0, NULL);
}

#define kPaletteEntryBytes  3                   /* R G B */

/* part of a decoded picture (inside it) as 16-bit pixels, row by row at out: 8-bit through the palette (index 0
   left alone when skipZero), 16-bit as stored (bit 15 too), 24-bit R G B and 32-bit B G R x cut to 5 bits a
   channel; nothing when the picture has no pixels */
void Picture16(const Image_t *pic, const Rect &part, uint16_t *out, int outRowBytes, bool skipZero)
{
    int width = part.right - part.left;
    int height = part.bottom - part.top;

    if (pic == NULL || pic->ImagePtr == NULL || width <= 0 || height <= 0)
        return;
    int depth = (pic->DataType + 7) & ~7;
    if (depth == 8 && pic->PalettePtr == NULL)
        return;
    for (int y = 0; y < height; y++) {
        const unsigned char *in = pic->ImagePtr + (size_t)(part.top + y) * pic->RowBytes
                                  + (size_t)part.left * (depth / 8);
        uint16_t *to = (uint16_t *)((char *)out + (ptrdiff_t)y * outRowBytes);
        switch (depth) {
        case 8:
            for (int x = 0; x < width; x++) {
                if (skipZero && in[x] == 0)
                    continue;
                const unsigned char *rgb = pic->PalettePtr + in[x] * kPaletteEntryBytes;
                to[x] = Pixel::From8(rgb[0], rgb[1], rgb[2]);
            }
            break;
        case 16:
            memcpy(to, in, (size_t)width * sizeof(uint16_t));
            break;
        case 24:
            for (int x = 0; x < width; x++, in += 3)
                to[x] = Pixel::From8(in[0], in[1], in[2]);
            break;
        case 32:
            for (int x = 0; x < width; x++, in += 4)
                to[x] = Pixel::From8(in[2], in[1], in[0]);
            break;
        }
    }
}

void PicturePart16(PicHandle pic, const Rect &part, uint16_t *pixels)
{
    Rect all;
    Rect from;
    int width = part.right - part.left;
    int height = part.bottom - part.top;

    if (pic == NULL || pixels == NULL || width <= 0 || height <= 0)
        return;
    memset(pixels, 0, (size_t)width * height * sizeof(uint16_t));
    QDGetPictureBounds(pic, &all);
    if (!SectRect(&part, &all, &from))
        return;
    Picture16(pic, from, pixels + (size_t)(from.top - part.top) * width + (from.left - part.left),
              width * (int)sizeof(uint16_t), false);
}

/*
 * Named apart from the resource manager's ReleaseResource at 0x004ce370,
 * which is a different function; the other TUs still declare this one under
 * the shared name and want reconciling.
 */
// FUNCTION: EVNOVA 0x004b9130
void QDReleaseResource(PicHandle pic)
{
    if (gArtGone != NULL)
        (*gArtGone)(pic);
    ImageDelete(pic);
}

// FUNCTION: EVNOVA 0x004b9140
void QDGetPictureBounds(PicHandle pic, Rect *r)
{
    SetRect(r, 0, 0, pic->Width, pic->Height);
}

// FUNCTION: EVNOVA 0x004bbb80
Image_t *GetCIcon(short id)
{
    char **h;
    Image_t *icon;
    int err;

    h = GetResource('cicn', id);
    if (h != NULL) {
        icon = (Image_t *)AllocAPointer(sizeof(Image_t));
        LockAHandle(h);
        err = ImageParseCicn(icon, (Word8 *)*h, GetAHandleSize(h));
        ReleaseResource(h);
        if (err == 0 && !FitsRect(icon)) {
            ImageDestroy(icon);
            err = 1;
        }
        if (err != 0) {
            static int said;

            LogBadPicture(&said, "cicn", id);
            DeallocAPointer(icon);
            return NULL;
        }
        return icon;
    }
    return NULL;
}

// FUNCTION: EVNOVA 0x004bbbf0
void nv_BlitImageOr(Rect *dstRect, Image_t *icon)
{
    PixMap src;

    if (icon == NULL || dstRect == NULL)
        return;
    if (CurrentGrafPort == NULL)
        return;

    ImageAsPixMap(&src, icon);
    CopyBits((BitMapPtr)&src, GetPortBitMapForCopyBits(CurrentGrafPort),
             &src.bounds, dstRect, 1, NULL);
}

// FUNCTION: EVNOVA 0x004bbcb0
void DisposeCIcon(Image_t *icon)
{
    if (gArtGone != NULL)
        (*gArtGone)(icon);
    ImageDelete(icon);
}

// FUNCTION: EVNOVA 0x004bbcc0
void QDGetCIconBounds(Image_t *icon, Rect *r)
{
    SetRect(r, 0, 0, icon->Width, icon->Height);
}

#define kPixPatFullColor    1                   /* patType */
#define kPixPatHeaderSize   10                  /* patType, patMap, patData */
#define kPixMapSize         50

// BUG (CE F18): the swaps shift the signed value right, so a field whose last byte is >= 0x80
// reads with 0xFF above that byte; such a plug-in ppat fails validation, gets a black
// palette (ctSize >= 128) or skips that colour entry (a colour index >= 128)
#define SWAP16(val) (val >> 8 | (unsigned)val << 8)
#define SWAP32(val) (val >> 24 | (val & 0xff0000) >> 8 | (val & 0xff00) << 8 | (unsigned)val << 24)

static short ReadShort(const void *data)
{
    return SWAP16((short)Load16(data));
}

static int32_t ReadLong(const void *data)
{
    return SWAP32((int32_t)Load32(data));
}

/* the pixel rows and the colour table lie inside the resource, and the image fits the allocator's 32-bit size */
static bool PPatFits(const unsigned char *src, Word32 size, int dataOffset, uint64_t rowBytes, uint64_t width,
                     uint64_t height, int depth, int32_t ctabOffset)
{
    short count = ReadShort(src + ctabOffset + kCtabSizeOffset);
    uint64_t colors = count > 0 ? count : 0;

    return width * height <= UINT32_MAX
        && BytesFit(size, dataOffset, (height - 1) * rowBytes + (width * depth + 7) / 8)
        && BytesFit(size, (uint64_t)ctabOffset + kCtabHeaderSize, colors * kCtabEntrySize);
}

/* The PixPat header, its PixMap, the pixels expanded to one byte each and the colour
   table as RGB triplets: an IMAGE8_PAL image. Returns 0, or 1 with the image released.
   Offsets are read as shorts, ctSize as the entry count, each colour component as its low byte. */
static int ImageParsePPat(Image_t *image, const void *ppat, Word32 size)
{
    const unsigned char *src;
    const unsigned char *map;
    const unsigned char *data;
    const unsigned char *ctab;
    unsigned char *dst;
    Word8 *palette;
    unsigned short rowBytes;
    short mapOffset;
    short dataOffset;
    short depth;
    short count;
    short index;
    int32_t width;
    int32_t height;
    int32_t ctabOffset;
    int perByte;
    int mask;
    int x;
    int y;
    int i;

    memset(image, 0, sizeof(Image_t));
    if (size < kPixPatHeaderSize)
        return 1;
    src = (const unsigned char *)ppat;
    mapOffset = ReadLong(src + 2);
    dataOffset = ReadLong(src + 6);
    if (ReadShort(src) == kPixPatFullColor && mapOffset > 0 && dataOffset > 0
            && BytesFit(size, mapOffset, kPixMapSize)) {
        map = src + mapOffset;
        rowBytes = ReadShort(map + 4);
        height = ReadShort(map + 10) - ReadShort(map + 6);
        width = ReadShort(map + 12) - ReadShort(map + 8);
        depth = ReadShort(map + 32);
        ctabOffset = ReadLong(map + 42);
        if ((rowBytes & kPixMapFlagMask) == kPixMapFlag && width > 0 && height > 0
                && ReadShort(map + 14) == 0 && ReadShort(map + 16) == 0
                && (depth == 1 || depth == 2 || depth == 4 || depth == 8)
                && ctabOffset > 0 && BytesFit(size, ctabOffset, kCtabHeaderSize)
                && PPatFits(src, size, dataOffset, rowBytes & kRowBytesMask, width, height, depth, ctabOffset)) {
            data = src + dataOffset;
            dst = (unsigned char *)TryAllocAPointer((Word32)width * (Word32)height);
            if (dst == NULL)
                return 1;
            image->ImagePtr = dst;
            image->Width = width;
            image->Height = height;
            image->RowBytes = width;
            image->DataType = IMAGE8_PAL;

            rowBytes &= kRowBytesMask;
            perByte = 8 / depth;
            mask = (1 << depth) - 1;
            for (y = 0; y < height; y++) {
                for (x = 0; x < width; x++)
                    *dst++ = data[y * rowBytes + x / perByte]
                             >> (8 - depth - x % perByte * depth) & mask;
            }

            ctab = src + ctabOffset;
            palette = (Word8 *)AllocAPointer(kPaletteBytes);
            image->PalettePtr = palette;
            count = ReadShort(ctab + 6);
            ctab += 8;
            for (i = 0; i < count; i++) {
                index = ReadShort(ctab);
                if (index >= 0 && index < 256) {
                    palette[index * 3] = ctab[3];
                    palette[index * 3 + 1] = ctab[5];
                    palette[index * 3 + 2] = ctab[7];
                }
                ctab += 8;
            }
            return 0;
        }
    }
    ImageDestroy(image);
    return 1;
}

// FUNCTION: EVNOVA 0x004bbd40
void DisposePixPat(Image_t *pat)
{
    if (gArtGone != NULL)
        (*gArtGone)(pat);
    ImageDelete(pat);
}

// FUNCTION: EVNOVA 0x004bbd50
Image_t *GetPixPat(short id)
{
    char **h;
    Image_t *pat;
    int err;

    h = GetResource('ppat', id);
    if (h != NULL) {
        pat = (Image_t *)AllocAPointer(sizeof(Image_t));
        LockAHandle(h);
        err = ImageParsePPat(pat, *h, GetAHandleSize(h));
        ReleaseResource(h);
        if (err != 0) {
            static int said;

            LogBadPicture(&said, "ppat", id);
            DeallocAPointer(pat);
            return NULL;
        }
        return pat;
    }
    return NULL;
}
