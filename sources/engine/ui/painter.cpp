/* painter.cpp -- UI::Painter through the port's GPU canvas; a port of pixels alone takes fills, pictures, copies */
#include "painter.h"

#include <algorithm>
#include <vector>
#include "canvas.h"
#include "dialogs.h"
#include "fontraster.h"
#include "game.h"
#include "gameconst.h"
#include "render.h"
#include "spriteworld.h"
#include "textlayout.h"
#include "uiscale.h"

namespace UI {

namespace {

constexpr short kBoldFace = 1;
constexpr short kTitleSize = 18;
constexpr short kSystemSize = 12;
constexpr short kVersionSize = 9;

/* the style's font and size, plain */
TextLayout::Font Lookup(Style style)
{
    switch (style) {
    case Style::Small:
        break;
    case Style::Status:
        return { statusFontID, statusFontSize[0], 0 };
    case Style::StatusLarge:
        return { statusFontID, statusFontSize[1], 0 };
    case Style::Menu:
        return { menuFontID, menuTextSize, 0 };
    case Style::Button:
        return { buttonFontID, buttonFontSize, 0 };
    case Style::Title:
        return { gTimesFont, kTitleSize, 0 };
    case Style::System:
        return { 0, kSystemSize, 0 };
    case Style::Comm:
        return { 0, kCommTextSize, 0 };
    case Style::Version:
        return { smallTextFont, kVersionSize, 0 };
    }
    return { smallTextFont, smallTextSize, 0 };
}

/* the style's font as the layout takes it: its own, Small's when the font cache has no such font */
TextLayout::Font FontOf(Style style, bool bold)
{
    short face = bold ? kBoldFace : 0;
    TextLayout::Font font = Lookup(style);
    FontSpec found;

    if (!GetFont(font.id, font.size, face, &found))
        font = Lookup(Style::Small);
    font.face = face;
    return font;
}

TextLayout::Font FontOf(const TextSpec &spec)
{
    return FontOf(spec.style, spec.bold);
}

/* the port of the list List or ListSelect is drawing */
CGrafPtr listPort;

/* the port has pixels to draw on: one without a GPU target */
bool OnPixels(CGrafPtr port)
{
    return port->pix.baseAddr != NULL;
}

/* a drawing the pixels of a port without a GPU target do not take */
void NotDrawn()
{
    static int said;

    PlatDebugLogOnce(&said, "painter: only fills, pictures and plain copies are drawn on a port without a GPU target");
}

} // namespace

/* -- Surface -- */

Surface::Surface(const GWorldContainer &world) : port(world.world) {}

Surface::Surface(SWFrameRec *frame) : port(frame != nullptr ? frame->framePort : nullptr) {}

Surface Surface::Screen()
{
    return Surface(gWind != NULL ? GetCWindowGrafPort(gWind) : nullptr);
}

Surface Surface::Load()
{
    return Surface(loadPort);
}

// FUNCTION: EVNOVA 0x004d17a0
Surface Surface::Dialog(DialogPtr dlg)
{
    return Surface(dlg != NULL ? GetDialogPort(dlg) : nullptr);
}

/* -- Painter -- */

Painter::Painter(const Surface &target) : port(target.port), canvas(Canvas::Open(target.port))
{
    GetPort(&previous);
    pen.h = pen.v = 0;
    penOffset = 0;
    if (port != nullptr)
        SetPort(port);
}

Painter::~Painter()
{
    if (canvas != nullptr)
        canvas->Close();
    SetPort(previous);
}

bool Painter::Bind()
{
    if (port == nullptr)
        return false;
    SetPort(port);
    return true;
}

/* -- shapes -- */

void Painter::Fill(const Rect &r, const RGBColor &colour)
{
    Rect box = r;

    if (!Bind())
        return;
    if (canvas != nullptr) {
        canvas->Fill(r, colour);
        return;
    }
    if (!OnPixels(port))
        return;
    RGBColor ink = colour;
    FillRectWithColor(&box, &ink);
}

void Painter::FillDevice(const Rect &device, const RGBColor &colour)
{
    if (Bind() && canvas != nullptr)
        canvas->FillDevice(device, colour);
}

void Painter::Clear(const Rect &r)
{
    if (Bind() && canvas != nullptr)
        canvas->Clear(r);
}

bool Painter::Drawn()
{
    if (!Bind())
        return false;
    if (canvas != nullptr)
        return true;
    NotDrawn();
    return false;
}

void Painter::Frame(const Rect &r, const RGBColor &colour)
{
    if (Drawn())
        canvas->Frame(r, colour);
}

void Painter::Line(short h0, short v0, short h1, short v1, const RGBColor &colour, short width)
{
    if (Drawn())
        canvas->Line(h0, v0, h1, v1, colour, width);
}

void Painter::Oval(const Rect &r, const RGBColor &colour, short width)
{
    if (Drawn())
        canvas->Oval(r, colour, width);
}

void Painter::FillOval(const Rect &r, const RGBColor &colour)
{
    if (Drawn())
        canvas->Oval(r, colour, -1);
}

void Painter::Pattern(const Rect &r, PixPatHandle pattern)
{
    if (Drawn())
        canvas->Pattern(r, pattern);
}

/* -- pictures and copies -- */

void Painter::Picture(PicHandle pic, const Rect &dst)
{
    Rect box = dst;

    if (!Bind())
        return;
    if (canvas != nullptr)
        canvas->Picture(pic, dst);
    else if (OnPixels(port))
        DrawPicHandle(pic, &box);
}

void Painter::PictureScaled(PicHandle pic, const Rect &dst)
{
    if (Drawn())
        canvas->PictureScaled(pic, dst);
}

void Painter::ImageScaled(PlatImage *image, int width, int height, const Rect &dst, Blit mode)
{
    if (Drawn())
        canvas->ImageScaled(image, width, height, dst, mode);
}

void Painter::Icon(CIconHandle icon, const Rect &dst, IconFit fit)
{
    if (Drawn())
        canvas->Icon(icon, dst, fit);
}

void Painter::Copy(const Surface &from, const Rect &src, const Rect &dst, Blit mode)
{
    if (port == nullptr || from.port == nullptr)
        return;
    if (canvas != nullptr) {
        canvas->Copy(from.port, src, dst, mode);
        return;
    }
    if (mode != Blit::Copy || from.port->target != NULL || !OnPixels(from.port) || !OnPixels(port)) {
        NotDrawn();
        return;
    }
    CopyBits(GetPortBitMapForCopyBits(from.port), GetPortBitMapForCopyBits(port), &src, &dst, 0, NULL);
}

void Painter::CopyMasked(const Surface &from, const Surface &mask, const Rect &src, const Rect &maskRect,
                         const Rect &dst)
{
    if (from.port != nullptr && mask.port != nullptr && Drawn())
        canvas->CopyMasked(from.port, mask.port, src, maskRect, dst);
}

void Painter::Sprite(DrawProcPtr draw, SWFrameRec *sprite, const Rect &src, const Rect &dst)
{
    if (Drawn())
        canvas->Sprite(draw, sprite, src, dst);
}

Painter::Composition::Composition(Painter &painter, const Rect &area) : canvas(painter.canvas), began(false)
{
    if (canvas != nullptr)
        began = canvas->BeginComposition(area);
}

Painter::Composition::~Composition()
{
    if (began)
        canvas->EndComposition();
}

/* -- in device pixels -- */

Painter::Clip::Clip(Painter &painter, const Rect &area) : canvas(painter.canvas), began(false)
{
    if (canvas != nullptr)
        began = canvas->BeginClip(area);
}

Painter::Clip::~Clip()
{
    if (began)
        canvas->EndClip();
}

void Painter::LineDevice(float x0, float y0, float x1, float y1, const RGBColor &colour, float width)
{
    if (Drawn())
        canvas->LineDevice(x0, y0, x1, y1, colour, width);
}

void Painter::RingDevice(int x, int y, float radius, float pen, const RGBColor &colour)
{
    if (Drawn())
        canvas->RoundDevice(x, y, radius, std::max(pen, 0.0f), colour);
}

void Painter::DiscDevice(int x, int y, float radius, const RGBColor &colour)
{
    if (Drawn())
        canvas->RoundDevice(x, y, radius, -1, colour);
}

void Painter::OvalDevice(const Rect &device, const RGBColor &colour, int pen)
{
    if (Drawn())
        canvas->OvalDevice(device, colour, pen);
}

void Painter::LineStepsDevice(int x0, int y0, int x1, int y1, const RGBColor &colour, int pen)
{
    if (Drawn())
        canvas->LineStepsDevice(x0, y0, x1, y1, colour, pen);
}

void Painter::PictureDevice(PicHandle pic, const PlatRect &place, Blit mode)
{
    if (Drawn())
        canvas->PictureDevice(pic, place, mode);
}

void Painter::IconDevice(CIconHandle icon, const PlatRect &place)
{
    if (Drawn())
        canvas->IconDevice(icon, place);
}

void Painter::ImageDevice(PlatImage *image, float left, float top, float width, float height, Blit mode)
{
    if (Drawn())
        canvas->ImageDevice(image, left, top, width, height, mode);
}

int Painter::TextDevice(int x, int y, const std::string &text, const TextSpec &spec)
{
    TextLayout::Setup setup;

    if (!Drawn() || !TextLayout::SetupFor(FontOf(spec), port->pix, &setup))
        return x;
    /* the baseline lies under the pen as Text puts it */
    int baseline = y - Mapping(port->pix).DeviceLengthY(setup.size - setup.ascent);
    return canvas->TextDevice(setup, x, baseline, text.data(), (uint32_t)text.size(), spec.colour);
}

int Painter::DeviceX(short h) const
{
    return port != nullptr ? Mapping(port->pix).X(h) : h;
}

int Painter::DeviceY(short v) const
{
    return port != nullptr ? Mapping(port->pix).Y(v) : v;
}

/* -- text -- */

/* text from the pen in spec's font; the pen moves to its end */
void Painter::CanvasText(const std::string &text, const TextSpec &spec, const Rect *clip, const Rect *deviceClip)
{
    TextLayout::Setup setup;

    if (!TextLayout::SetupFor(FontOf(spec), port->pix, &setup))
        return;
    TextLayout::Pen at = { pen.h, pen.v, penOffset };
    canvas->Text(setup, at, text.data(), (uint32_t)text.size(), spec.colour, clip, deviceClip);
    pen.h = at.h;
    penOffset = at.deviceOffset;
}

int Painter::CanvasWrapped(const Rect &box, const void *text, uint32_t length, const TextSpec &spec, int scroll,
                           const TextSpan *spans, int spanCount)
{
    TextLayout::Setup setup;

    if (!TextLayout::SetupFor(FontOf(spec), port->pix, &setup))
        return 0;
    return canvas->TextWrapped(setup, box, text, length, spec.colour, scroll, spans, spanCount);
}

/* from h on in spec, clipped when the clips are given; the pen is kept after the text */
short Painter::TextAt(short h, short v, const std::string &text, const TextSpec &spec, const Rect *clip,
                      const Rect *deviceClip)
{
    if (!Drawn())
        return h;
    Pen(h, v);
    CanvasText(text, spec, clip, deviceClip);
    return pen.h;
}

short Painter::Text(short h, short v, const std::string &text, const TextSpec &spec)
{
    return TextAt(h, v, text, spec, nullptr, nullptr);
}

short Painter::Text(short h, short v, const std::string &text, const TextSpec &spec, const Rect &clip,
                    const Rect *deviceClip)
{
    return TextAt(h, v, text, spec, &clip, deviceClip);
}

short Painter::Measure(const std::string &text, const TextSpec &spec)
{
    if (!Bind())
        return 0;
    return TextLayout::MeasureAnsi(FontOf(spec), port->pix, text.c_str());
}

int Painter::DeviceWidth(const std::string &text, int count, const TextSpec &spec)
{
    if (!Bind())
        return 0;
    return TextLayout::MacRomanDeviceWidth(FontOf(spec), port->pix, text.data(), std::min(count, (int)text.size()));
}

int Painter::WrappedHeight(const void *text, int32_t length, int width, const TextSpec &spec)
{
    if (!Bind())
        return 0;
    return TextLayout::WrappedHeight(FontOf(spec), port->pix, (const char *)text, length, width);
}

short Painter::FontSize(const TextSpec &spec)
{
    return FontOf(spec).size;
}

short Painter::CapsCenteredV(short top, short bottom, const TextSpec &spec)
{
    return TextLayout::CapsCenteredV(FontOf(spec), top, bottom);
}

// FUNCTION: EVNOVA 0x004cd1f0
// MAC: _DrawIndString i386 0x00072fd8 ppc 0x0007be50
short Painter::Text(const std::string &text, const TextSpec &spec)
{
    if (!penSet || !Drawn())
        return pen.h;
    CanvasText(text, spec);
    return pen.h;
}

void Painter::Pen(short h, short v)
{
    pen.h = h;
    pen.v = v;
    penOffset = 0;
    penSet = true;
}

// FUNCTION: EVNOVA 0x004622f0
short Painter::Text(short left, short right, short v, const std::string &text, const TextSpec &spec, Align align)
{
    short h = left;

    if (!Drawn())
        return h;
    short width = TextLayout::MeasureAnsi(FontOf(spec), port->pix, text.c_str());
    if (align == Align::Center)
        h = (short)((left + right) / 2 - width / 2);
    else
        h = (short)(right - width);
    Pen(h, v);
    CanvasText(text, spec);
    return pen.h;
}

void Painter::TextBox(const Rect &box, const void *text, int32_t length, const TextSpec &spec,
                      const RGBColor &background)
{
    if (!Drawn())
        return;
    canvas->Fill(box, background);
    CanvasWrapped(box, text, (uint32_t)length, spec, 0, NULL, 0);
}

int Painter::TextSpans(const Rect &box, const void *text, uint32_t length, const TextSpec &spec, int scroll,
                       const TextSpan *spans, int spanCount)
{
    if (!Drawn())
        return 0;
    return CanvasWrapped(box, text, length, spec, scroll, spans, spanCount);
}

short Painter::Measure(const std::string &text, Style style)
{
    if (!Bind())
        return 0;
    return TextLayout::MeasureAnsi(FontOf(style, false), port->pix, text.c_str());
}

short Painter::MeasureUnscaled(const std::string &text, Style style)
{
    PixMap unscaled = {};
    unscaled.bounds.right = 1;
    unscaled.bounds.bottom = 1;
    unscaled.width = 1;
    unscaled.height = 1;
    return TextLayout::MeasureAnsi(FontOf(style, false), unscaled, text.c_str());
}

short Painter::DrawnWidth(const void *text, int length, Style style)
{
    if (!Bind())
        return 0;
    return TextLayout::MeasureMacRoman(FontOf(style, false), port->pix, (const char *)text, length);
}

int Painter::WrappedHeight(const void *text, int32_t length, int width, Style style)
{
    if (!Bind())
        return 0;
    return TextLayout::WrappedHeight(FontOf(style, false), port->pix, (const char *)text, length, width);
}

int Painter::SpansHeight(const Rect &box, const void *text, uint32_t length, Style style)
{
    if (!Bind())
        return 0;
    return TextLayout::SpansHeight(FontOf(style, false), port->pix, text, length, box);
}

int Painter::LineHeight(Style style)
{
    if (!Bind())
        return 0;
    return TextLayout::LineHeight(FontOf(style, false));
}

/* -- Toolbox records: measured in the style's font on this surface, drawn here -- */

void Painter::EditSetText(TEHandle te, const void *text, int32_t length, Style style)
{
    if (!Bind())
        return;
    TESetText(text, length, te, FontOf(style, false), port->pix);
}

void Painter::EditMeasure(TEHandle te, Style style)
{
    if (!Bind())
        return;
    TECalText(te, FontOf(style, false), port->pix);
}

// FUNCTION: EVNOVA 0x004bcf30
void Painter::EditDraw(TEHandle te, const Rect &area, const TextSpec &spec, const RGBColor &background)
{
    if (!Bind())
        return;
    Fill(area, background);
    TextSpans(area, (*te)->text, (uint32_t)(*te)->textLength, spec, (*te)->viewRect.top - (*te)->destRect.top,
              NULL, 0);
    ScreenEndScene();
}

void Painter::EditScroll(TEHandle te, short dv, const TextSpec &spec, const RGBColor &background)
{
    if (!Bind())
        return;
    TEPinScroll(0, dv, te);
    EditDraw(te, (*te)->viewRect, spec, background);
    nv_UpdateDialogWindow(0);
}

void Painter::List(ScrollRec **list)
{
    if (!Bind())
        return;
    listPort = port;
    LUpdate(list);
    listPort = nullptr;
}

void Painter::ListSelect(ScrollRec **list, bool on, Point cell)
{
    if (!Bind())
        return;
    listPort = port;
    LSetSelect(on, cell, list);
    listPort = nullptr;
}

Surface Painter::ListSurface()
{
    return Surface(listPort);
}

} // namespace UI
