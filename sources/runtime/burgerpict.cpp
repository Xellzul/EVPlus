/* burgerpict.cpp -- BurgerLib's ImImageParsePict: a QuickDraw PICT, PackBits rows or a QuickTime-compressed picture, decoded into an Image_t. Notes: Research/notes/burgerpict.md */


#include "burger.h"
#include "macport.h"
#include "media.h"
#include "unaligned.h"

#include <limits.h>

/* the ImageDescription in a QuickTime-compressed PICT opcode */
#pragma pack(push, 2)
typedef struct ImageDescription {
    int32_t idSize;                                 /* +0x00 */
    uint32_t cType;                         /* +0x04 */
    int32_t resvd1;                                 /* +0x08 */
    short resvd2;                                /* +0x0c */
    short dataRefIndex;                          /* +0x0e */
    short version;                               /* +0x10 */
    short revisionLevel;                         /* +0x12 */
    int32_t vendor;                                 /* +0x14 */
    int32_t temporalQuality;                        /* +0x18 */
    int32_t spatialQuality;                         /* +0x1c */
    short width;                                 /* +0x20 */
    short height;                                /* +0x22 */
    int32_t hRes;                                   /* +0x24 */
    int32_t vRes;                                   /* +0x28 */
    int32_t dataSize;                               /* +0x2c */
    short frameCount;                            /* +0x30 */
    unsigned char name[32];                      /* +0x32 */
    short depth;                                 /* +0x52 */
    short clutID;                                /* +0x54 */
} ImageDescription;
#pragma pack(pop)

/* the PICT PixMap record after its rowBytes and bounds, host order */
typedef struct PICTPixmap_t {
    short version;                               /* +0x00 */
    short pack_type;                             /* +0x02 */
    int32_t pack_size;                              /* +0x04 */
    int32_t horizontal_resolution;                  /* +0x08 */
    int32_t vertical_resolution;                    /* +0x0c */
    short pixel_type;                            /* +0x10 */
    short bits_per_pixel;                        /* +0x12 */
    short component_count;                       /* +0x14 */
    short component_size;                        /* +0x16 */
    int32_t plane_bytes;                            /* +0x18 */
    int32_t table;                                  /* +0x1c */
    int32_t reserved;                               /* +0x20 */
} PICTPixmap_t;

#define kPixMapRowFlag      0x8000      /* rowBytes: a PixMap, not a BitMap */
#define kDeviceIndexFlag    0x8000      /* ctFlags: entries are in order, ignore their values */
#define kVariableLength     -1

/* PICT opcodes this decoder acts on */
#define opClip              0x0001
#define opPicVersion        0x0011
#define opBkPixPat          0x0012
#define opFillPixPat        0x0014
#define opRGBBkCol          0x001b
#define opLongText          0x0028
#define opFramePoly         0x0070
#define opInvertPoly        0x0077
#define opBitsRect          0x0090
#define opBitsRgn           0x0091
#define opPackBitsRect      0x0098
#define opPackBitsRgn       0x0099
#define opDirectBitsRect    0x009a
#define opDirectBitsRgn     0x009b
#define opLongComment       0x00a1
#define opEndPic            0x00ff
#define opHeaderOp          0x0c00
#define opCompressedQuickTime   0x8200
#define opUncompressedQuickTime 0x8201

static __inline Word16 SwapShort(Word16 v)
{
    Word16 t;

    t = v;
    t = __builtin_bswap16(t);
    return t;
}

static __inline Word32 SwapLong(Word32 v)
{
    Word32 t;

    t = v;
    t = __builtin_bswap32(t);
    return t;
}

#define BigShort(p)     SwapShort(Load16(p))
#define BigLong(p)      SwapLong(Load32(p))

/* the data bytes after each opcode up to 0xa1; kVariableLength marks the ones whose
   data opens with its own length word. The archive's names: codes, MacStandardPalette */
static const int codes[0xa2] = {
    0, 0, 8, 2, 2, 2, 4, 4, 2, 8, 8, 4, 4, 2, 4, 4,
    8, 1, 0, 0, 0, 2, 2, 0, 0, 0, 6, 6, 0, 6, 0, 6,
    8, 4, 6, 2, -1, -1, -1, -1, 0, 0, 0, 0, -1, -1, -1, -1,
    8, 8, 8, 8, 8, 8, 8, 8, 0, 0, 0, 0, 0, 0, 0, 0,
    8, 8, 8, 8, 8, 8, 8, 8, 0, 0, 0, 0, 0, 0, 0, 0,
    8, 8, 8, 8, 8, 8, 8, 8, 0, 0, 0, 0, 0, 0, 0, 0,
    12, 12, 12, 12, 12, 12, 12, 12, 4, 4, 4, 4, 4, 4, 4, 4,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, -1, -1, -1, -1, -1, -1, 0, 0, 0, 0, -1, -1, -1, -1,
    2, 0
};

/* a BitMap's two colours: index 0 white, everything else black */
static const Word8 MacStandardPalette[256 * 3] = {
    0xff, 0xff, 0xff
};

/* the depths DecodeImage and the image types handle */
static bool PictDepthSupported(Word Depth)
{
    return Depth == 1 || Depth == 2 || Depth == 4 || Depth == 8 || Depth == 16 || Depth == 24 || Depth == 32;
}

/* the frame is not empty, fits a Rect, and DecodeImage's output fits the allocator's 32-bit size */
static bool PictSizeFits(const Image_t *ImagePtr, Word Depth)
{
    int Width = (int)ImagePtr->Width;               /* a difference of two 16-bit values */
    int Height = (int)ImagePtr->Height;
    uint64_t PixelBytes = Depth >= 8 ? Depth / 8 : 1;

    return Width > 0 && Height > 0 && Width <= SHRT_MAX && Height <= SHRT_MAX
        && PixelBytes * Width * Height <= UINT32_MAX;
}

/* ReadPixmap (archive ?ReadPixmap). */
// FUNCTION: EVNOVA 0x004fca30
const Word8 *ReadPixmap(PICTPixmap_t *Output, const Word8 *Input)
{
    Output->version = BigShort(Input);
    Output->pack_type = BigShort(Input + 2);
    Output->pack_size = BigLong(Input + 4);
    Output->horizontal_resolution = BigLong(Input + 8);
    Output->vertical_resolution = BigLong(Input + 12);
    Output->pixel_type = BigShort(Input + 16);
    Output->bits_per_pixel = BigShort(Input + 18);
    Output->component_count = BigShort(Input + 20);
    Output->component_size = BigShort(Input + 22);
    Output->plane_bytes = BigLong(Input + 24);
    Output->table = BigLong(Input + 28);
    Output->reserved = BigLong(Input + 32);
    return Input + 36;
}

/* ExpandBuffer (archive ?ExpandBuffer). */
// FUNCTION: EVNOVA 0x004fcac0
const Word8 *ExpandBuffer(Word8 *Output, const Word8 *Input, Word32 *LengthPtr, Word Depth)
{
    Word32 Count;
    Word8 *WorkPtr;
    Word Value;

    Count = *LengthPtr;
    if (Count) {
        switch (Depth) {
        case 8:
        case 16:
        case 24:
        case 32:
            return Input;
        case 4:
            *LengthPtr = Count * 2;
            WorkPtr = Output;
            do {
                Value = *Input++;
                WorkPtr[0] = Value >> 4;
                WorkPtr[1] = Value & 0xf;
                WorkPtr += 2;
            } while (--Count);
            break;
        case 2:
            *LengthPtr = Count * 4;
            WorkPtr = Output;
            do {
                Value = *Input++;
                WorkPtr[0] = (Value >> 6) & 3;
                WorkPtr[1] = (Value >> 4) & 3;
                WorkPtr[2] = (Value >> 2) & 3;
                WorkPtr[3] = Value & 3;
                WorkPtr += 4;
            } while (--Count);
            break;
        case 1:
            *LengthPtr = Count * 8;
            WorkPtr = Output;
            do {
                Value = *Input++;
                WorkPtr[0] = (Value >> 7) & 1;
                WorkPtr[1] = (Value >> 6) & 1;
                WorkPtr[2] = (Value >> 5) & 1;
                WorkPtr[3] = (Value >> 4) & 1;
                WorkPtr[4] = (Value >> 3) & 1;
                WorkPtr[5] = (Value >> 2) & 1;
                WorkPtr[6] = (Value >> 1) & 1;
                WorkPtr[7] = Value & 1;
                WorkPtr += 8;
            } while (--Count);
            break;
        }
    }
    return Output;
}

/* DecodeImage (archive ?DecodeImage). */
// FUNCTION: EVNOVA 0x004fcc00
Word8 *DecodeImage(const Word8 *Input, Image_t *ImagePtr, Word32 RowBytes, Word Depth)
{
    const Word8 *SrcPtr;
    Word Repeat;
    Word8 *Output;
    Word8 *ExpandPtr;
    Word RowSize;
    Word PackedSize;
    Word BufferSize;
    Word ExpandSize;
    Word32 Run;
    Word32 Length;
    Word8 *WorkPtr;
    Word Index;
    Word8 *PackedPtr;
    Word RunSize;
    Word32 Code;
    Word Count;
    Word8 *DestPtr;
    Word Height;
    Word32 RawLength;
    Word Remaining;
    Word Swap;

    RowBytes &= 0x7fff;
    RowSize = ImagePtr->Width;
    RunSize = 1;
    if (Depth == 16) {
        RowSize <<= 1;
        RunSize = 2;
    } else if (Depth == 32) {
        RowSize <<= 2;
    } else if (Depth == 24) {
        RowSize *= 3;
    }
    if (!RowBytes) {
        RowBytes = RowSize;
    }
    BufferSize = ImagePtr->Width << 2;
    ExpandSize = BufferSize > 1024 ? BufferSize : 1024;     /* a 128-byte 1-bit run widens to 1024 */
    Output = (Word8 *)AllocAPointerClear(RowSize * ImagePtr->Height);
    if (Output) {
        PackedPtr = (Word8 *)AllocAPointer(BufferSize + ExpandSize);
        if (PackedPtr) {
            ExpandPtr = PackedPtr + BufferSize;
            Height = ImagePtr->Height;
            DestPtr = Output;
            do {
                if (RowBytes < 8) {
                    RawLength = RowBytes;
                    SrcPtr = ExpandBuffer(ExpandPtr, Input, &RawLength, Depth);
                    if (RawLength > RowSize) {          /* the row's padding */
                        RawLength = RowSize;
                    }
                    memcpy(DestPtr, SrcPtr, RawLength);
                    Input += RowBytes;
                } else {
                    PackedSize = *Input++;
                    if (RowBytes > 250) {
                        PackedSize = (PackedSize << 8) + *Input++;
                    }
                    if (PackedSize > BufferSize) {
                        NonFatal("Buffer overrun");
                        DeallocAPointer(Output);
                        Output = NULL;
                        break;
                    }
                    if (PackedSize) {
                        WorkPtr = DestPtr;
                        memcpy(PackedPtr, Input, PackedSize);
                        Input += PackedSize;
                        Index = 0;
                        Remaining = RowSize;
                        do {
                            Code = PackedPtr[Index];
                            if (!(Code & 0x80)) {
                                Run = (Code + 1) * RunSize;
                                Length = Run;
                                SrcPtr = ExpandBuffer(ExpandPtr, PackedPtr + Index + 1, &Length, Depth);
                                if (Remaining < Length) {
                                    Length = Remaining;
                                }
                                Remaining -= Length;
                                memcpy(WorkPtr, SrcPtr, Length);
                                WorkPtr += Length;
                                Index += Run + 1;
                            } else {
                                Repeat = (Code ^ 0xff) + 2;
                                Length = RunSize;
                                SrcPtr = ExpandBuffer(ExpandPtr, PackedPtr + Index + 1, &Length, Depth);
                                do {
                                    if (Remaining < Length) {
                                        Length = Remaining;
                                    }
                                    Remaining -= Length;
                                    memcpy(WorkPtr, SrcPtr, Length);
                                    WorkPtr += Length;
                                } while (--Repeat);
                                Index += RunSize + 1;
                            }
                        } while (Index < PackedSize);
                    }
                }
                if (Depth == 24) {
                    Word Width2;
                    Word Width;
                    const Word8 *Src1;

                    memcpy(ExpandPtr, DestPtr, RowSize);
                    Src1 = ExpandPtr;
                    WorkPtr = DestPtr;
                    Width = ImagePtr->Width;
                    if (Width) {
                        Width2 = Width * 2;
                        Count = Width;
                        do {
                            WorkPtr[0] = Src1[0];
                            WorkPtr[1] = Src1[Width];
                            WorkPtr[2] = Src1[Width2];
                            WorkPtr += 3;
                            ++Src1;
                        } while (--Count);
                    }
                } else if (Depth == 32) {
                    Word Width2;
                    Word Width;
                    const Word8 *Src1;

                    memcpy(ExpandPtr, DestPtr + ImagePtr->Width, RowSize - ImagePtr->Width);   /* past the alpha plane */
                    Src1 = ExpandPtr;
                    WorkPtr = DestPtr;
                    Width = ImagePtr->Width;
                    if (Width) {
                        Width2 = Width * 2;
                        Count = Width;
                        do {
                            WorkPtr[0] = Src1[0];
                            WorkPtr[1] = Src1[Width];
                            WorkPtr[2] = Src1[Width2];
                            WorkPtr += 3;
                            ++Src1;
                        } while (--Count);
                    }
                    DestPtr -= ImagePtr->Width;
                } else if (Depth == 16) {
                    Swap = ImagePtr->Width;
                    if (Swap) {
                        WorkPtr = DestPtr;
                        do {
                            *(Word16 *)WorkPtr = SwapShort(*(Word16 *)WorkPtr);
                            WorkPtr += 2;
                        } while (--Swap);
                    }
                }
                DestPtr += RowSize;
            } while (--Height);
            DeallocAPointer(PackedPtr);
            return Output;
        }
        DeallocAPointer(PackedPtr);
    }
    return NULL;
}

// FUNCTION: EVNOVA 0x004fd0a0
Word ImageParsePict(Image_t *ImagePtr, const Word8 *InputPtr)
{
    PICTPixmap_t Pixmap;
    Word Version;
    Word Opcode;
    Word Length;
    Word RowBytes;
    Word Flags;
    Word Count;
    Word Index;
    Word i;
    Word8 *WorkPtr;
    const Word8 *DataPtr;
    Word Parity;
    Rect PixBounds;
    Rect SrcRect;
    Rect MatteRect;
    Word32 MatteSize;
    Word32 MaskSize;
    Word Width;
    Word Height;
    Rect DestRect;
    short Err;
    Word32 Size;

    memset(ImagePtr, 0, sizeof(Image_t));
    Parity = (Word)(uintptr_t)InputPtr & 1;        /* opcodes are word aligned to the picture's start */
    ImagePtr->Width = BigShort(InputPtr + 8) - BigShort(InputPtr + 4);
    ImagePtr->Height = BigShort(InputPtr + 6) - BigShort(InputPtr + 2);
    InputPtr += 10;                     /* picSize, picFrame */
    do {
        Opcode = *InputPtr++;
    } while (!Opcode);
    if (Opcode != opPicVersion) {
        NonFatal("0x11 not found in PICT image. Probably bad data.\n");
        ImageDestroy(ImagePtr);
        return 1;
    }
    Version = InputPtr[0];
    if (Version == 2) {
        if (InputPtr[1] != 0xff) {
            NonFatal("0x02,0xFF not found in header. Bad version?\n");
            ImageDestroy(ImagePtr);
            return 1;
        }
        ++InputPtr;
    } else if (Version != 1) {
        NonFatal("Bad version\n");
        ImageDestroy(ImagePtr);
        return 1;
    }
    ++InputPtr;

    Opcode = 0;
    for (;;) {
        if (Version == 1 || ((Word)(uintptr_t)InputPtr & 1) != Parity) {
            Opcode = *InputPtr++;
        }
        if (Version == 2) {
            Opcode = BigShort(InputPtr);
            InputPtr += 2;
        }
        if (Opcode <= opLongComment) {
            switch (Opcode) {
            case opClip:
                Length = BigShort(InputPtr);
                if (Length == 10 && !(InputPtr[2] & 0x80) && !(InputPtr[4] & 0x80)) {
                    Width = BigShort(InputPtr + 8) - BigShort(InputPtr + 4);
                    Height = BigShort(InputPtr + 6) - BigShort(InputPtr + 2);
                    ImagePtr->Width = Width;
                    ImagePtr->Height = Height;
                }
                InputPtr += Length;
                break;
            case opBkPixPat:
            case 0x13:
            case opFillPixPat:
                NonFatal("Found unsupported pattern opcode 0x%02X\n", Opcode);
                ImageDestroy(ImagePtr);
                return 1;
            case opRGBBkCol:
                InputPtr += 6;
                break;
            case opFramePoly:
            case 0x71:
            case 0x72:
            case 0x73:
            case 0x74:
            case 0x75:
            case 0x76:
            case opInvertPoly:
                InputPtr += BigShort(InputPtr);
                break;
            case opBitsRect:
            case opBitsRgn:
            case opPackBitsRect:
            case opPackBitsRgn:
            case opDirectBitsRect:
            case opDirectBitsRgn:
                if (Opcode != opDirectBitsRect && Opcode != opDirectBitsRgn) {
                    RowBytes = BigShort(InputPtr);
                    InputPtr += 2;
                } else {
                    RowBytes = BigShort(InputPtr + 4);  /* past the baseAddr */
                    InputPtr += 6;
                }
                PixBounds.top = BigShort(InputPtr);
                PixBounds.left = BigShort(InputPtr + 2);
                PixBounds.bottom = BigShort(InputPtr + 4);
                PixBounds.right = BigShort(InputPtr + 6);
                InputPtr += 8;
                if (!ImagePtr) {
                    ImageDestroy(ImagePtr);
                    return 1;
                }
                if (Opcode == opDirectBitsRect || Opcode == opDirectBitsRgn ||
                    (RowBytes & kPixMapRowFlag)) {
                    InputPtr = ReadPixmap(&Pixmap, InputPtr);
                    if (Pixmap.bits_per_pixel == 32 && Pixmap.component_count != 4) {
                        Pixmap.bits_per_pixel = 24;
                    }
                }
                if (Opcode != opDirectBitsRect && Opcode != opDirectBitsRgn) {
                    if (!ImagePtr->PalettePtr) {
                        ImagePtr->PalettePtr = (Word8 *)AllocAPointerClear(sizeof(MacStandardPalette));
                        memcpy(ImagePtr->PalettePtr, MacStandardPalette, sizeof(MacStandardPalette));
                    }
                    if (RowBytes & kPixMapRowFlag) {
                        Flags = BigShort(InputPtr + 4);
                        Count = BigShort(InputPtr + 6) + 1;
                        InputPtr += 8;                  /* ctSeed, ctFlags, ctSize */
                        i = 0;
                        Flags &= kDeviceIndexFlag;
                        do {
                            Index = BigShort(InputPtr);
                            if (Flags) {
                                Index = i;
                            }
                            if (Index < 256) {
                                WorkPtr = ImagePtr->PalettePtr + Index * 3;
                                WorkPtr[0] = InputPtr[2];
                                WorkPtr[1] = InputPtr[4];
                                WorkPtr[2] = InputPtr[6];
                            }
                            InputPtr += 8;
                        } while (++i < Count);
                    }
                }
                SrcRect.top = BigShort(InputPtr);
                SrcRect.left = BigShort(InputPtr + 2);
                SrcRect.bottom = BigShort(InputPtr + 4);
                SrcRect.right = BigShort(InputPtr + 6);
                DestRect.top = BigShort(InputPtr + 8);
                DestRect.left = BigShort(InputPtr + 10);
                DestRect.bottom = BigShort(InputPtr + 12);
                DestRect.right = BigShort(InputPtr + 14);
                InputPtr += 18;                         /* srcRect, dstRect, mode */
                if (Opcode == opBitsRgn || Opcode == opPackBitsRgn || Opcode == opDirectBitsRgn) {
                    InputPtr += (short)BigShort(InputPtr);  /* maskRgn */
                }
                if (Opcode != opDirectBitsRect && Opcode != opDirectBitsRgn &&
                    !(RowBytes & kPixMapRowFlag)) {
                    Pixmap.bits_per_pixel = 1;
                }
                if (!PictDepthSupported(Pixmap.bits_per_pixel) || !PictSizeFits(ImagePtr, Pixmap.bits_per_pixel)) {
                    ImageDestroy(ImagePtr);
                    return 1;
                }
                ImagePtr->ImagePtr = DecodeImage(InputPtr, ImagePtr, RowBytes, Pixmap.bits_per_pixel);
                if (Pixmap.bits_per_pixel <= 8) {
                    ImagePtr->RowBytes = ImagePtr->Width;
                    ImagePtr->DataType = IMAGE8_PAL;
                    if (!ImagePtr->PalettePtr) {
                        ImagePtr->PalettePtr = (Word8 *)AllocAPointer(sizeof(MacStandardPalette));
                        memcpy(ImagePtr->PalettePtr, MacStandardPalette, sizeof(MacStandardPalette));
                    }
                } else if (Pixmap.bits_per_pixel == 16) {
                    ImagePtr->RowBytes = ImagePtr->Width * 2;
                    ImagePtr->DataType = IMAGE555;
                } else {
                    ImagePtr->RowBytes = ImagePtr->Width * 3;
                    ImagePtr->DataType = IMAGE888;
                }
                return 0;
            case opLongComment:
                Length = BigShort(InputPtr + 2);
                InputPtr += 4;
                InputPtr += Length;
                break;
            default:
                if (codes[Opcode] == kVariableLength) {
                    InputPtr += 2;
                } else {
                    InputPtr += codes[Opcode];
                }
                break;
            }
        }

        if (Opcode == opHeaderOp) {
            InputPtr += 24;
        } else if (Opcode == opLongText) {
            InputPtr += 4;                              /* the pen location */
            InputPtr += InputPtr[0] + 1;
        } else if ((Opcode >= 0xb0 && Opcode <= 0xcf) || (Opcode >= 0x8000 && Opcode <= 0x80ff)) {
            /* reserved, no data */
        } else if (Opcode == opCompressedQuickTime) {
            Size = BigLong(InputPtr);
            InputPtr += 4;
            /* matrix at +2, the matte (size +0x26, rect +0x34), the mask (size +0x40),
               then the matte and mask data and the ImageDescription */
            DataPtr = InputPtr;
            MatteSize = BigLong(InputPtr + 0x26);
            MatteRect.top = BigShort(InputPtr + 0x34);
            MatteRect.left = BigShort(InputPtr + 0x36);
            MatteRect.bottom = BigShort(InputPtr + 0x38);
            MatteRect.right = BigShort(InputPtr + 0x3a);
            MaskSize = BigLong(InputPtr + 0x40);
            DataPtr += 0x44;
            DataPtr += MatteSize + MaskSize;
            if (BigLong(DataPtr) == sizeof(ImageDescription)) {
                ImageDescription Desc;
                Word8 *Pixels;
                Word32 QTRowBytes;
                Word32 Rows;
                int PixelSize;

                memcpy(&Desc, DataPtr, sizeof Desc);
                Desc.idSize = SwapLong(Desc.idSize);
                Desc.cType = SwapLong(Desc.cType);
                Desc.width = SwapShort(Desc.width);
                Desc.height = SwapShort(Desc.height);
                Desc.dataSize = SwapLong(Desc.dataSize);
                Desc.depth = SwapShort(Desc.depth);
                DataPtr += Desc.idSize;

                /* decoded to 16 bits for depth 16, to 32 for 24 and 32, else to 8 (1-8 bit colour, 33-40 gray) */
                if (Desc.depth == 16)
                    PixelSize = 16;
                else if (Desc.depth == 24 || Desc.depth == 32)
                    PixelSize = 32;
                else
                    PixelSize = 8;
                QTRowBytes = ((Word32)Desc.width * (PixelSize / 8) + 3) & ~3U;
                /* the picture is ImagePtr->Height rows; the decoder writes the description's height */
                Rows = (Word32)Desc.height > ImagePtr->Height ? (Word32)Desc.height : ImagePtr->Height;
                Pixels = NULL;
                Err = 1;
                if (Desc.width > 0 && Desc.height > 0 && (int)ImagePtr->Width > 0 && (int)ImagePtr->Height > 0
                        && ImagePtr->Height <= SHRT_MAX
                        && (Word32)Desc.width >= ImagePtr->Width && (uint64_t)QTRowBytes * Rows <= UINT32_MAX) {
                    Pixels = (Word8 *)AllocAPointer(QTRowBytes * Rows);
                    if (Pixels != NULL
                            && MediaDecodeImage(Desc.cType, Desc.width, Desc.height, Desc.depth, DataPtr,
                                                Desc.dataSize, Pixels, (int32_t)QTRowBytes, PixelSize) == 0)
                        Err = 0;
                }
                if (!Err) {
                    ImagePtr->RowBytes = QTRowBytes;
                    ImagePtr->ImagePtr = Pixels;
                    switch (PixelSize) {
                    case 8:
                        ImagePtr->DataType = IMAGE8_PAL;
                        break;
                    case 16:
                        ImagePtr->DataType = IMAGE555;
                        break;
                    case 32:
                        ImagePtr->DataType = IMAGE8888;
                        break;
                    }
                    if (PixelSize == 16) {
                        int Rows16;
                        int Skip;
                        Word16 *SwapPtr;

                        Rows16 = ImagePtr->Height;
                        Skip = ImagePtr->RowBytes - ImagePtr->Width * 2;
                        SwapPtr = (Word16 *)ImagePtr->ImagePtr;
                        do {
                            int Pixels16;

                            Pixels16 = ImagePtr->Width;
                            do {
                                *SwapPtr = SwapShort(*SwapPtr);
                                ++SwapPtr;
                            } while (--Pixels16);
                            SwapPtr = (Word16 *)((Word8 *)SwapPtr + Skip);
                        } while (--Rows16);
                    }
                    if (ImagePtr->DataType == IMAGE8_PAL && !ImagePtr->PalettePtr) {
                        ImagePtr->PalettePtr = (Word8 *)AllocAPointer(sizeof(MacStandardPalette));
                        memcpy(ImagePtr->PalettePtr, MacStandardPalette, sizeof(MacStandardPalette));
                    }
                } else {
                    DeallocAPointer(Pixels);
                    NonFatal("Unable to decompress QT PICT.\n");
                }
                return 0;
            }
            InputPtr += Size;
        } else if (Opcode == opUncompressedQuickTime) {
            InputPtr += BigLong(InputPtr) + 4;
        } else if (Opcode == opEndPic || Opcode == 0xffff) {
            break;
        } else if ((Opcode >= 0xd0 && Opcode <= 0xfe) || (Opcode >= 0x8100 && Opcode <= 0xffff)) {
            InputPtr += BigShort(InputPtr);
        } else if (Opcode >= 0x100 && Opcode <= 0x7fff) {
            InputPtr += (Opcode >> 7) & 0xff;
        }
    }
    ImageDestroy(ImagePtr);
    return 1;
}
