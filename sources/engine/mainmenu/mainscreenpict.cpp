/* mainscreenpict.cpp -- the main screen's animated logo and three button slides drawn on the load page each tick (win 0x0048c3c0). Notes: Research/notes/mainscreenpict.md */


#include "render.h"
#include "game.h"
#include "uiscale.h"
#include "painter.h"
#include "canvas.h"

void MenuStrip::Load(short picID)
{
    Dispose();
    pic = GetPicture(picID);
}

void MenuStrip::Dispose()
{
    if (!frames.empty()) {
        UI::Canvas::FlushAll();
        for (PlatImage *image : frames)
            if (image != NULL)
                PlatImageDestroy(image);
        std::vector<PlatImage *>().swap(frames);
    }
    if (pic != NULL) {
        QDReleaseResource(pic);
        pic = NULL;
    }
}

void MenuStrip::Draw(UI::Painter &painter, short index, short width, short height, const Rect &dest)
{
    Rect part;
    Rect all;
    Rect inside;
    Rect to;

    if (pic == NULL || index < 0 || width <= 0 || height <= 0)
        return;
    SetRect(&part, 0, index * height, width, (index + 1) * height);
    QDGetPictureBounds(pic, &all);
    /* the frame's rows and columns past the picture are black */
    if (!SectRect(&part, &all, &inside) || inside.right - inside.left != width
            || inside.bottom - inside.top != height)
        painter.Fill(dest, UI::kBlack);
    if (inside.right <= inside.left || inside.bottom <= inside.top)
        return;
    int insideWidth = inside.right - inside.left;
    int insideHeight = inside.bottom - inside.top;
    if ((size_t)index >= frames.size())
        frames.resize((size_t)index + 1, NULL);
    if (frames[index] == NULL) {
        std::vector<uint16_t> pixels((size_t)insideWidth * insideHeight);
        PicturePart16(pic, inside, pixels.data());
        frames[index] = PlatImageCreate(insideWidth, insideHeight, pixels.data(), NULL);
    }
    to = inside;
    OffsetRect(&to, dest.left - part.left, dest.top - part.top);
    painter.ImageScaled(frames[index], insideWidth, insideHeight, to);
}

// FUNCTION: EVNOVA 0x0048c3c0
// MAC: _MainScreenAnimDraw i386 0x00016146 ppc 0x00019eb4
void MainScreenAnimDraw(void)
{
    UI::MenuScale menu;
    short i;

    UI::Painter art(UI::Surface::Load());

    if (logoStrip.Loaded()) {
        logoDestRect.right = logoDestRect.left + gMainPicWidthDelta;
        logoDestRect.bottom = logoDestRect.top + gMainPicHeightDelta;
        logoStrip.Draw(art, logoIndex, gMainPicWidthDelta, gMainPicHeightDelta, logoDestRect);
    }

    for (i = 0; i < 3; i++) {
        if (slideStrip[i].Loaded()) {
            if (slideIndex[i] >= 0 && slideIndex[i] < slideFrameCount[i]) {
                slideDestRect[i].right = slideDestRect[i].left + slideFrameSize[i].width;
                slideDestRect[i].bottom = slideDestRect[i].top + slideFrameSize[i].height;
                slideStrip[i].Draw(art, slideIndex[i], slideFrameSize[i].width, slideFrameSize[i].height,
                                   slideDestRect[i]);
            }
        }
    }
}
