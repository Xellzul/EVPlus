/* painter.h -- the interface's drawing: text styles, surfaces, the Painter; a call names its colour, font, place */
#pragma once

#include <string>
#include "platform.h"
#include "scaleddraw.h"

struct TextPane;

namespace UI {

class Canvas;

/* a text style: font and size read from the game's data at each draw; an unknown font is drawn as Small */
enum class Style : unsigned char {
    Small,          /* smallTextFont at smallTextSize: lists, descriptions, labels */
    Status,         /* the status bar's font at its first size */
    StatusLarge,    /* the status bar's font at its second size */
    Menu,           /* the main menu's font */
    Button,         /* the picture buttons' labels */
    Title,          /* the dialogs' font at 18: spaceport, ship and mission titles */
    System,         /* the dialogs' font at 12 */
    Comm,           /* the dialogs' font at the comm strip's size */
    Version,        /* Small's font at 9 */
};

enum class Align : unsigned char { Center, Right };

/* an icon on an unscaled surface whose size differs from its box: skipped, or stretched to the box */
enum class IconFit : unsigned char { ExactSize, Stretch };

/* how a copy combines with what is there */
enum class Blit : unsigned char {
    Copy,
    AddOver,
    AdMax,
    Over,           /* laid over by its own alpha */
};

inline constexpr RGBColor kBlack = { 0, 0, 0 };
inline constexpr RGBColor kWhite = { 0xff, 0xff, 0xff };

struct TextSpec {
    Style style;
    RGBColor colour;
    bool bold = false;
};

/* something drawn on or copied from (screen, offscreen port, dialog, sprite frame); it does not own it */
class Surface {
public:
    explicit Surface(const TargetContainer &container);
    explicit Surface(SWFrameRec *frame);

    static Surface Screen();                /* the game window */
    static Surface Load();                  /* the scratch page a dialog is drawn on before it is shown */
    static Surface Dialog(DialogPtr dlg);

private:
    friend class Painter;

    explicit Surface(CGrafPtr port) : port(port) {}

    CGrafPtr port;
};

/* draws on one surface; Painters nest; a null one, or one on a port without a GPU target, draws nothing */
class Painter {
public:
    explicit Painter(const Surface &target);
    ~Painter();
    Painter(const Painter &) = delete;
    Painter &operator=(const Painter &) = delete;

    /* -- shapes -- */
    void Fill(const Rect &r, const RGBColor &colour);
    void FillDevice(const Rect &device, const RGBColor &colour);   /* in the surface's device pixels */
    /* see-through on a surface shown over something (the screen over the space view); black elsewhere */
    void Clear(const Rect &r);
    void Frame(const Rect &r, const RGBColor &colour);         /* one pixel wide, inside r */
    void Line(short h0, short v0, short h1, short v1, const RGBColor &colour, short width = 1);
    void Oval(const Rect &r, const RGBColor &colour, short width = 1);     /* its outline, inside r */
    void FillOval(const Rect &r, const RGBColor &colour);
    void Pattern(const Rect &r, PixPatHandle pattern);

    /* -- pictures and copies -- */
    void Picture(PicHandle pic, const Rect &dst);              /* stretched to dst */
    /* from its own size to dst by the pixel-art filter; pixel for pixel when the sizes match; none inside a
       Composition */
    void PictureScaled(PicHandle pic, const Rect &dst);
    /* an image of width x height the caller keeps and frees after Canvas::FlushAll, scaled as PictureScaled and
       blended by `mode'; none inside a Composition */
    void ImageScaled(PlatImage *image, int width, int height, const Rect &dst, Blit mode = Blit::Copy);
    /* colour 0 is transparent */
    void Icon(CIconHandle icon, const Rect &dst, IconFit fit = IconFit::ExactSize);
    void Copy(const Surface &from, const Rect &src, const Rect &dst, Blit mode = Blit::Copy);
    /* a sprite frame, blended as its draw proc blends it */
    void Sprite(DrawProcPtr draw, SWFrameRec *sprite, const Rect &src, const Rect &dst);

    /* while it lives, pictures drawn into area are put together and stretched onto a scaled surface as one */
    class Composition {
    public:
        Composition(Painter &painter, const Rect &area);
        ~Composition();
        Composition(const Composition &) = delete;
        Composition &operator=(const Composition &) = delete;

    private:
        Canvas *canvas;
        bool began;                 /* the canvas began one for this: ended with it */
    };

    /* -- in the surface's device pixels: for what is placed finer than a logical pixel -- */

    /* while it lives, drawing on this surface is kept to area; it ends before another Painter draws there */
    class Clip {
    public:
        Clip(Painter &painter, const Rect &area);
        ~Clip();
        Clip(const Clip &) = delete;
        Clip &operator=(const Clip &) = delete;

    private:
        Canvas *canvas;
        bool began;                 /* this Clip set the canvas's clip, so it ends it */
    };

    /* `width' device pixels wide, the pen hanging right of and under the points, both ends drawn, edges feathered */
    void LineDevice(float x0, float y0, float x1, float y1, const RGBColor &colour, float width);
    /* a circle around the device point, radius and pen in device pixels, its edges feathered: a ring `pen' wide
       inside the radius, or filled */
    void RingDevice(int x, int y, float radius, float pen, const RGBColor &colour);
    void DiscDevice(int x, int y, float radius, const RGBColor &colour);
    /* hard edged, as Oval and Line draw: a circle centred in the device rect, radius half its height, a ring `pen'
       wide; a line of pen-wide blocks at each device step, the last step left out */
    void OvalDevice(const Rect &device, const RGBColor &colour, int pen);
    void LineStepsDevice(int x0, int y0, int x1, int y1, const RGBColor &colour, int pen);
    /* stretched to the place: a picture as Picture stretches it, an icon as Icon does */
    void PictureDevice(PicHandle pic, const PlatRect &place, Blit mode);
    void IconDevice(CIconHandle icon, const PlatRect &place);
    /* an image the caller keeps and frees after Canvas::FlushAll, stretched by the nearest pixel */
    void ImageDevice(PlatImage *image, float left, float top, float width, float height, Blit mode);
    /* text whose pen is at the device point; returns the device x after it */
    int TextDevice(int x, int y, const std::string &text, const TextSpec &spec);
    /* a logical column / row of this painter's surface in device pixels */
    int DeviceX(short h) const;
    int DeviceY(short v) const;

    /* -- text: a string's bytes are the game's own (Mac Roman); the baseline is at v -- */

    /* from h on; returns the pen's h after the text */
    short Text(short h, short v, const std::string &text, const TextSpec &spec);
    /* from h on, clipped to clip in pixel-map coordinates and, if set, to deviceClip in device pixels */
    short Text(short h, short v, const std::string &text, const TextSpec &spec, const Rect &clip,
               const Rect *deviceClip = nullptr);
    /* the width of text in spec's font, measured as Measure(text, style) measures */
    short Measure(const std::string &text, const TextSpec &spec);
    /* the device width Text draws the first count bytes of text at, in spec's font */
    int DeviceWidth(const std::string &text, int count, const TextSpec &spec);
    /* the height of text wrapped as Measure measures it, into width, in spec's font */
    int WrappedHeight(const void *text, int32_t length, int width, const TextSpec &spec);
    /* from h on, its capitals in the middle of the rows top .. bottom - 1 as the device draws them, kept to
       deviceClip if set; returns the pen v of the logical row holding the drawn baseline, top when nothing
       can be drawn */
    short TextCapsCentered(short h, short top, short bottom, const std::string &text, const TextSpec &spec,
                           const Rect *deviceClip = nullptr);
    /* continues where this painter's last Text ended or Pen put it; draws nothing before one */
    short Text(const std::string &text, const TextSpec &spec);
    void Pen(short h, short v);
    /* placed between left and right: centred, or ending at right */
    short Text(short left, short right, short v, const std::string &text, const TextSpec &spec, Align align);
    /* word-wrapped into box over a filled background */
    void TextBox(const Rect &box, const void *text, int32_t length, const TextSpec &spec,
                 const RGBColor &background);
    void TextBox(const Rect &box, const std::string &text, const TextSpec &spec, const RGBColor &background)
    {
        TextBox(box, text.data(), (int32_t)text.size(), spec, background);
    }
    /* wrapped over what is there, scrolled up by scroll rows, spans in their colours; returns all lines' height */
    int TextSpans(const Rect &box, const void *text, uint32_t length, const TextSpec &spec, int scroll,
                  const TextSpan *spans, int spanCount);

    /* Measure: the layout width (bytes up to a NUL as ANSI, '&' a mark); DrawnWidth: the width Text draws */
    short Measure(const std::string &text, Style style);
    /* Measure's width at UI scale 1, without a surface */
    static short MeasureUnscaled(const std::string &text, Style style);
    short DrawnWidth(const void *text, int length, Style style);
    /* WrappedHeight: wrapped as Measure measures; SpansHeight: as TextBox, TextSpans wrap; LineHeight: a line */
    int WrappedHeight(const void *text, int32_t length, int width, Style style);
    int SpansHeight(const Rect &box, const void *text, uint32_t length, Style style);
    int LineHeight(Style style);

    /* -- a text pane's text, a List Manager list's rows and scroll bar -- */
    void PaneSetText(TextPane &pane, std::string text, Style style);               /* wrapped in the style */
    void PaneMeasure(TextPane &pane, Style style);                                 /* wrapped again */
    void PaneDraw(const TextPane &pane, const Rect &area, const TextSpec &spec, const RGBColor &background);
    /* scrolled by dv rows, pinned to its ends, drawn, and the current dialog's window shown */
    void PaneScroll(TextPane &pane, short dv, const TextSpec &spec, const RGBColor &background);
    void List(ScrollRec **list);
    void ListSelect(ScrollRec **list, bool on, Point cell);                        /* a row (de)selected, drawn */
    /* the surface of the list being drawn, for its draw proc; draws nothing outside List and ListSelect */
    static Surface ListSurface();

private:
    bool Bind();
    bool Drawn();                   /* bound, with a canvas */
    short TextAt(short h, short v, const std::string &text, const TextSpec &spec, const Rect *clip,
                 const Rect *deviceClip);
    void CanvasText(const std::string &text, const TextSpec &spec, const Rect *clip = nullptr,
                    const Rect *deviceClip = nullptr);
    int CanvasWrapped(const Rect &box, const void *text, uint32_t length, const TextSpec &spec, int scroll,
                      const TextSpan *spans, int spanCount);

    CGrafPtr port;
    Canvas *canvas;                 /* the port's, when it has a GPU target: drawn when its last Painter is done */
    CGrafPtr previous;
    Point pen;                      /* where the next continued Text starts */
    int32_t penOffset;
    bool penSet = false;
};

} // namespace UI
