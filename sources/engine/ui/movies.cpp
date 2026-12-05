/* movies.cpp -- full-screen and looping movies */

#include "dialogs.h"
#include "stellar.h"
#include "gameutil.h"
#include "player.h"
#include "render.h"
#include "uiscale.h"
#include "screen.h"
#include "painter.h"
#include "canvas.h"
#include "platform.h"
#include <vector>

/* a movie's decoded frames: 16-bit pixels of the box's device size, shown through an image */
struct MovieFrame {
    std::vector<uint16_t> pixels;
    PlatImage *image = NULL;
    int width = 0;
    int height = 0;
    Rect box = {};
};

Movie loopingMovie = NULL;
static MovieFrame loopingFrame;         /* the looping movie's frames */
static DialogPtr loopingDialog;         /* the dialog it plays in */

/* the movie's frames decoded at the device size of `box' on `port'; an empty box decodes nothing */
static void DecodeInto(MovieFrame &frame, Movie movie, CGrafPtr port, const Rect &box)
{
    Rect device = UI::Mapping(port->pix).DeviceRect(box);
    int width = device.right - device.left;
    int height = device.bottom - device.top;

    frame.box = box;
    if (width <= 0 || height <= 0)
        return;
    frame.image = PlatImageCreate(width, height, NULL, NULL);
    if (frame.image == NULL)
        return;
    frame.pixels.assign((size_t)width * height, 0);
    frame.width = width;
    frame.height = height;
    MovieSetTarget(movie, frame.pixels.data(), width * (int)sizeof(uint16_t), width, height, 0);
}

/* the frame just decoded into the image */
static void UpdateFrame(MovieFrame &frame)
{
    PlatRect all = { 0, 0, frame.width, frame.height };

    if (frame.image == NULL)
        return;
    UI::Canvas::FlushAll();
    PlatImageUpdatePart(frame.image, &all, frame.pixels.data(), frame.width * (int)sizeof(uint16_t));
}

/* the image at the box's device corner, pixel for pixel */
static void DrawFrame(UI::Painter &p, const MovieFrame &frame)
{
    if (frame.image != NULL)
        p.ImageDevice(frame.image, (float)p.DeviceX(frame.box.left), (float)p.DeviceY(frame.box.top),
                      (float)frame.width, (float)frame.height, UI::Blit::Copy);
}

/* the frame's image and pixels freed; called after MovieClose */
static void DisposeFrame(MovieFrame &frame)
{
    if (frame.image != NULL) {
        UI::Canvas::FlushAll();
        PlatImageDestroy(frame.image);
        frame.image = NULL;
    }
    std::vector<uint16_t>().swap(frame.pixels);
    frame.width = 0;
    frame.height = 0;
}

// FUNCTION: EVNOVA 0x0049d7c0
// MAC: _StartLoopingMovie i386 0x00060266 ppc 0x00067fb8
void StartLoopingMovie(const std::string &name, DialogPtr dlg, const Rect &box)
{
    char path[kMoviePathMax];
    const char *names[1];

    if (settings.noMovies != 0)
        return;

    if (loopingMovie != NULL)
        EndLoopingMovie();

    names[0] = name.c_str();
    if (!MovieFindFile(names, 1, path, sizeof path))
        return;
    loopingMovie = MovieOpen(path);
    if (loopingMovie == NULL)
        return;
    DecodeInto(loopingFrame, loopingMovie, GetDialogPort(dlg), box);
    loopingDialog = dlg;
    MovieSetLoop(loopingMovie, 1);
    MovieRewind(loopingMovie);
    MovieStart(loopingMovie);
}

void DrawLoopingMovie(UI::Painter &p)
{
    if (loopingMovie != NULL)
        DrawFrame(p, loopingFrame);
}

// FUNCTION: EVNOVA 0x0049da80
// MAC: _LoopingMovieIdle i386 0x000558d9 ppc 0x0005db04
void LoopingMovieIdle(void)
{
    if (loopingMovie != NULL) {
        if (MovieDraw(loopingMovie)) {
            UpdateFrame(loopingFrame);
            UI::Painter p(UI::Surface::Dialog(loopingDialog));
            DrawLoopingMovie(p);
        }
        nv_UpdateDialogWindow(0);
    }
}

// FUNCTION: EVNOVA 0x0049dab0
// MAC: _EndLoopingMovie i386 0x00055934 ppc 0x0005db80
void EndLoopingMovie(void)
{
    if (loopingMovie != NULL) {
        MovieClose(loopingMovie);
        loopingMovie = NULL;
    }
    DisposeFrame(loopingFrame);
    loopingDialog = NULL;
}

/* The inputs that skip a movie, a bit each: any mouse button, Space, Return, keypad Enter. */
static unsigned MovieSkipInputs(void)
{
    return (MouseReadButtons() != 0 ? 1u : 0u) | (KeyIsDown(kScanSpace) != 0 ? 2u : 0u)
        | (KeyIsDown(kScanReturn) != 0 ? 4u : 0u) | (KeyIsDown(kScanPadEnter) != 0 ? 8u : 0u);
}

// FUNCTION: EVNOVA 0x0049db00
// MAC: _PlayQTMovie i386 0x00055957 ppc 0x0005dbc4
void PlayQTMovie(unsigned char *name, unsigned char doubled, unsigned char fade)
{
    unsigned held;
    unsigned down;
    char nameBuf[256];
    char path[kMoviePathMax];
    const char *names[1];
    short dw, dh;
    short w, h;
    int movieW, movieH;
    Rect movieBox;
    Rect box;
    Movie movie;
    MovieFrame frame;
    float ratio;

    if (settings.noMovies != 0)
        return;
    PStr2CStr(nameBuf, name);
    names[0] = nameBuf;
    if (!MovieFindFile(names, 1, path, sizeof path))
        return;
    movie = MovieOpen(path);
    if (movie == NULL)
        return;
    if (fade != 0) {
        FadeScreenOut();
        HideTheCursor();
    }
    MovieSize(movie, &movieW, &movieH);
    box.left = 0;
    box.top = 0;
    box.right = movieW;
    box.bottom = movieH;
    if (doubled != 0) {
        box.right = movieW * 2 + 1;
        box.bottom = movieH * 2 + 1;
    }
    /* shrunk to fit the screen if it is bigger, keeping its shape, and centred */
    w = UI::ScreenWidth();
    h = UI::ScreenHeight();
    dw = box.right - box.left;
    dh = box.bottom - box.top;
    if (dw > w) {
        ratio = w / (float)dw;
        dw = (short)(dw * ratio);
        dh = (short)(dh * ratio);
    }
    if (dh > h) {
        ratio = h / (float)dh;
        dw = (short)(dw * ratio);
        dh = (short)(dh * ratio);
    }
    SetRect(&box, 0, 0, dw, dh);
    SetRect(&movieBox, 0, 0, w, h);
    CenterRect(&box, &movieBox);
    /* each frame decoded is copied onto the screen */
    DecodeInto(frame, movie, GetCWindowGrafPort(gWind), box);
    InsetRect(&box, -1, -1);
    UI::Painter(UI::Surface::Screen()).Frame(box, UI::kBlack);
    MovieRewind(movie);
    if (fade != 0)
        FadeScreenIn();
    MovieStart(movie);
    /* only a new press skips: an input still down from before (the Return that confirmed a jump,
       the click on OK) counts once it has been let go */
    KeyboardKbhit();
    held = MovieSkipInputs();
    while (MovieDone(movie) == 0) {
        if (MovieDraw(movie)) {
            UpdateFrame(frame);
            {
                UI::Painter p(UI::Surface::Screen());
                DrawFrame(p, frame);
            }
            Screen::Changed();
            Screen::EndFrame();
        }
        KeyboardKbhit();
        down = MovieSkipInputs();
        held &= down;
        if ((down & ~held) != 0) {
            FlushEvents(0xf, 0);
            break;
        }
        LastTick = ReadTick();
        WaitTicks(2);
    }
    MovieStop(movie);
    if (fade != 0) {
        FadeScreenOut();
        ShowTheCursor();
    }
    MovieClose(movie);
    DisposeFrame(frame);
    RedrawDialogs(1);
}

// FUNCTION: EVNOVA 0x0049e3c0
// MAC: _PlayQTMovieFromDesc i386 0x00055f11 ppc 0x0005e194
void PlayQTMovieFromDesc(short id)
{

    strcpy(descTextPtr, "");
    LoadDescription(descTextPtr, id);
    if (descMovieName[0] != 0)
        PlayQTMovie(descMovieName, (descFlags & kDescMovieDoubled),
                    (descFlags & kDescMovieFade));
}
