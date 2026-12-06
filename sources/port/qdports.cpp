/* qdports.cpp -- QuickDraw ports: the current port, the screen port, GWorlds, pixel-map and window accessors */
#include "burger.h"
#include "macport.h"
#include "spriteworld.h"
#include "platform.h"
#include "pixel.h"

// FUNCTION: EVNOVA 0x004b8a70
BitMapPtr GetPortBitMapForCopyBits(CGrafPtr port)
{
    BitMapPtr bits;

    if (port == NULL)
        bits = NULL;
    else
        bits = (BitMapPtr)&port->pix;
    return bits;
}

// FUNCTION: EVNOVA 0x004b8a90
void SetPort(CGrafPtr port)
{
    CurrentGrafPort = port;
}

// FUNCTION: EVNOVA 0x004b8aa0
void GetPort(CGrafPtr *port)
{
    *port = CurrentGrafPort;
}

CGrafPort gGamePort;                    /* its device pixels are the screen's layer (Screen::Open) */

// FUNCTION: EVNOVA 0x004b8ae0
CGrafPtr OpenGamePort(Rect *bounds, const unsigned char *title)
{
    gGamePort.pix.bounds.top = bounds->top;
    gGamePort.pix.bounds.left = bounds->left;
    gGamePort.pix.bounds.bottom = bounds->bottom;
    gGamePort.pix.bounds.right = bounds->right;
    CurrentGrafPort = &gGamePort;
    return &gGamePort;
}

/* The pixels of a port: zeroed, each row ending on a 4-byte boundary; NewGWorld takes that stride. */
#define kRowAlignBits   32

static void *NewPortPixels(int width, int rows, int bits)
{
    size_t stride;

    stride = (size_t)((width * bits + kRowAlignBits - 1) / kRowAlignBits) * (kRowAlignBits / 8);
    return PlatCallocOrDie(stride != 0 ? stride : 1, rows > 0 ? rows : 1);
}

// FUNCTION: EVNOVA 0x004bb870
void NewGWorld(CGrafPtr *out, int depth, const Rect *bounds)
{
    int bitCount;
    CGrafPtr gw;

    switch (depth) {
    case 16:
        bitCount = 15;
        break;
    default:
        bitCount = depth;
        break;
    }
    gw = (CGrafPtr)AllocAPointer(sizeof(CGrafPort));
    gw->pix.bounds.top = bounds->top;
    gw->pix.bounds.left = bounds->left;
    gw->pix.bounds.bottom = bounds->bottom;
    gw->pix.bounds.right = bounds->right;
    gw->pix.pixelSize = depth;
    gw->backColor = RGBColor::Grey(0xff);
    gw->offscreen = 1;
    gw->pix.ctab = NULL;
    gw->pix.width = bounds->right - bounds->left;
    gw->pix.height = bounds->bottom - bounds->top;
    gw->depth = bitCount;
    /* one row more than the port is high, as the exe's bitmap has */
    gw->pixels = NewPortPixels(gw->pix.width, gw->pix.height + 1, depth);
    gw->pix.baseAddr = gw->pixels;
    gw->pix.rowBytes = (gw->pix.width * depth + 31) / 32 * 4;     /* rows padded to 4 bytes (NewPortPixels) */
    *out = gw;
}

int RowBytes16(int width)
{
    return (width * 16 + kRowAlignBits - 1) / kRowAlignBits * (kRowAlignBits / 8);
}

/* 16-bit pixels of their own, laid out as a port's: zeroed, rows padded to 4 bytes, one row more than bounds */
PixMapPtr NewPixels16(const Rect &bounds)
{
    PixMapPtr pm = (PixMapPtr)AllocAPointer(sizeof(PixMap));

    pm->bounds = bounds;
    pm->pixelSize = 16;
    pm->width = bounds.right - bounds.left;
    pm->height = bounds.bottom - bounds.top;
    pm->baseAddr = NewPortPixels(pm->width, pm->height + 1, 16);
    pm->rowBytes = RowBytes16(pm->width);
    return pm;
}

void DisposePixels16(PixMapPtr pm)
{
    if (pm == NULL)
        return;
    free(pm->baseAddr);
    DeallocAPointer(pm);
}

/* every pixel of the width x height set to one value; the row padding and the spare row stay as they are */
void FillPixels16(PixMapPtr pm, uint16_t pixel)
{
    for (int y = 0; y < pm->height; y++) {
        uint16_t *row = Pixel::Row(*pm, y);
        for (int x = 0; x < pm->width; x++)
            row[x] = pixel;
    }
}

/* an offscreen port without pixels, as big as its bounds, for drawing through a GPU target */
CGrafPtr NewPort(const Rect &bounds)
{
    CGrafPtr port = (CGrafPtr)AllocAPointer(sizeof(CGrafPort));

    port->pix.bounds = bounds;
    port->pix.width = bounds.right - bounds.left;
    port->pix.height = bounds.bottom - bounds.top;
    port->backColor = RGBColor::Grey(0xff);
    port->offscreen = 1;
    return port;
}

void (*gPortGone)(CGrafPtr port);

// FUNCTION: EVNOVA 0x004bba00
void DisposeGWorld(CGrafPtr port)
{
    if (port == NULL)
        return;
    if (gPortGone != NULL)
        (*gPortGone)(port);
    if (port->offscreen != 0)
        free(port->pixels);
    DeallocAPointer(port);
}

// FUNCTION: EVNOVA 0x004bba40
char *GetPixBaseAddr(PixMapPtr pm)
{
    return (char *)pm->baseAddr;
}

// FUNCTION: EVNOVA 0x004bba50
short GetPixRowBytes(PixMapPtr pm)
{
    return pm->rowBytes;
}

// FUNCTION: EVNOVA 0x004bba60
short GetPixDepth(PixMapPtr pm)
{
    return pm->pixelSize;
}

// FUNCTION: EVNOVA 0x004bba70
PixMapPtr GetGWorldPixMap(CGrafPtr world)
{
    return (PixMapPtr)world;
}


// FUNCTION: EVNOVA 0x004bba80
// FUNCTION: EVNOVA 0x004bba90
Rect *GetCWindowPortRect(CWindowPtr window)
{
    return &window->pix.bounds;
}

// FUNCTION: EVNOVA 0x004bbaa0
CGrafPtr GetCWindowGrafPort(CWindowPtr window)
{
    return window;
}

// FUNCTION: EVNOVA 0x004bbae0
PixMapPtr GetCWindowPixMap(CWindowPtr window)
{
    return &window->pix;
}
