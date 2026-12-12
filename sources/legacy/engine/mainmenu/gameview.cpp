/* gameview.cpp -- centre the 640x480 play area in the window (win 0x00486790). Notes: Research/notes/gameview.md */

#include "dialogs.h"
#include "game.h"
#include "missions.h"
#include "viewscale.h"
#include "uiscale.h"
#include "gameutil.h"
#include "render.h"
#include "sound.h"
#include "painter.h"

#define kViewWidth  640
#define kViewHeight 480


#define kIntroDescID   0x7fff

/*
 * Both log calls are stubs in the shipped build, so holding shift only
 * suppresses the briefing.
 */
// FUNCTION: EVNOVA 0x00486120
// MAC: _DoAboutBox i386 0x00015fb7 ppc 0x00019cc8
void DoAboutBox(void)
{
    StopIntroMusic(1);
    if ((KeyCheck(kScanLShift) != 0 || KeyCheck(kScanRShift) != 0)
        && didSpeak == 0 && gPause == 0) {
        CheckSpeechMgr();
        SpeakIt("Greetings professor Follkinn. Would you like to play a game?", 1);
        didSpeak = 1;
        return;
    } else {
        mainScreenBackgroundDirty = 1;
        LoadDescription(briefingTextPtr, kIntroDescID);
        MungeBriefing(0, -1);
        CopyBriefingText(textShowString, briefingTextPtr);
        ShowTextDialog(0, 1);
        mainScreenBackgroundDirty = 1;
    }
}

/* --- TrackMainScreenButtons (0x004861b0) --- */

/* h first, v second -- NOT a Point, whose v comes first */


#define kButtonDownSnd 0
#define kButtonUpSnd   1
#define kSoundChannel  10

/* one frame of a menu button drawn on the work page and that copied to the screen */
static void ShowMenuButton(SWFrameRec *frame, const Rect &box)
{
    UI::Painter(UI::Surface(View::UIWork())).Sprite(BlitPixieRLEDrawProc, frame, box, box);
    UI::Painter(UI::Surface::Screen()).Copy(UI::Surface(View::UIWork()), box, box);
    ScreenEndScene();
}

/* a button's up (0) or down (1) frame; frame 0 when the image has only one */
static SWFrameRec *ButtonFrame(SpritePtr button, short which)
{
    return button->frameArray[which < button->numFrames ? which : 0];
}

/*
 * Returns the button under the mouse at release, or -1. Each redraw reads the
 * frame rect out of buttonArray[0] even when it draws buttonArray[1], because
 * the two frames share a rect.
 */
// FUNCTION: EVNOVA 0x004861b0
// MAC: _TrackMainScreenButtons i386 0x000195b9 ppc 0x0001d30c
short TrackMainScreenButtons(Point where)
{
    UI::MenuScale menu;
    Rect box;
    Point pt;
    short i;
    short over;
    short hit;

    for (i = 0; i < kMainButtons; i++)
        if (menuButtonSprite[i] != NULL)
            SWSetSpriteLocation(menuButtonSprite[i],
                                (menuTopCorner.h + menuButtonPos[i].h),
                                (menuTopCorner.v + menuButtonPos[i].v));
    hit = -1;
    for (i = 0; i < kMainButtons; i++) {
        if (menuButtonSprite[i] != NULL
            && SWRLECollisionWithPoint(menuButtonSprite[i], &where)) {
            hit = i;
            break;
        }
    }
    if (hit != -1) {
        PlaySound(mainScreenSnd[kButtonDownSnd], kSoundChannel,
                  gSoundVolume, gSoundVolume);
        for (i = 0; i < kMainButtons; i++) {
            if (menuButtonSprite[i] != NULL) {
                box = menuButtonSprite[i]->frameArray[0]->frameRect;
                OffsetRect(&box, menuTopCorner.h + menuButtonPos[i].h,
                           menuTopCorner.v + menuButtonPos[i].v);
                SWSetSpriteLocation(menuButtonSprite[i],
                                    (menuTopCorner.h + menuButtonPos[i].h),
                                    (menuTopCorner.v + menuButtonPos[i].v));
                if (hit == i)
                    ShowMenuButton(ButtonFrame(menuButtonSprite[i], 1), box);
                else
                    ShowMenuButton(ButtonFrame(menuButtonSprite[i], 0), box);
            }
        }
        while (Button()) {
            BusyIdle();
            HandleIntroMusic(0);
            GetGlobalMouse(&pt);
            UI::Painter(UI::Surface(View::UIWork())).Copy(UI::Surface::Load(), rolloverDestRect, rolloverDestRect);
            MainScreenRolloverIdle();
            MainScreenRolloverDraw();
            UI::Painter(UI::Surface::Screen()).Copy(UI::Surface(View::UIWork()), rolloverDestRect, rolloverDestRect);
            over = -1;
            for (i = 0; i < kMainButtons; i++) {
                if (menuButtonSprite[i] != NULL
                    && SWRLECollisionWithPoint(menuButtonSprite[i], &pt)) {
                    over = i;
                    break;
                }
            }
            if (over != hit) {
                if (over <= kMainButtons - 1 && over >= 0) {
                    PlaySound(mainScreenSnd[kButtonDownSnd], kSoundChannel,
                              gSoundVolume, gSoundVolume);
                    box = menuButtonSprite[over]->frameArray[0]->frameRect;
                    OffsetRect(&box, menuTopCorner.h + menuButtonPos[over].h,
                               menuTopCorner.v + menuButtonPos[over].v);
                    SWSetSpriteLocation(menuButtonSprite[over],
                                        (menuTopCorner.h + menuButtonPos[over].h),
                                        (menuTopCorner.v + menuButtonPos[over].v));
                    ShowMenuButton(ButtonFrame(menuButtonSprite[over], 1), box);
                } else {
                    PlaySound(mainScreenSnd[kButtonUpSnd], kSoundChannel,
                              gSoundVolume, gSoundVolume);
                }
                if (hit <= kMainButtons - 1 && hit >= 0) {
                    box = menuButtonSprite[hit]->frameArray[0]->frameRect;
                    OffsetRect(&box, menuTopCorner.h + menuButtonPos[hit].h,
                               menuTopCorner.v + menuButtonPos[hit].v);
                    SWSetSpriteLocation(menuButtonSprite[hit],
                                        (menuTopCorner.h + menuButtonPos[hit].h),
                                        (menuTopCorner.v + menuButtonPos[hit].v));
                    ShowMenuButton(ButtonFrame(menuButtonSprite[hit], 0), box);
                }
            }
            hit = over;
        }
    }
    if (hit != -1)
        PlaySound(mainScreenSnd[kButtonUpSnd], kSoundChannel,
                  gSoundVolume, gSoundVolume);
    return hit;
}

// FUNCTION: EVNOVA 0x00486790
// MAC: _InitMainScreen i386 0x00016071 ppc 0x00019d9c
void InitMainScreen(void)
{
    short i;

    didSpeak = 0;
    onPlanet = 0;

    standardPicRect.left = (GetCWindowPortRect((WindowRef)gWind)->left
                      + GetCWindowPortRect((WindowRef)gWind)->right) / 2 - kViewWidth / 2;
    standardPicRect.top = (GetCWindowPortRect((WindowRef)gWind)->top
                     + GetCWindowPortRect((WindowRef)gWind)->bottom) / 2 - kViewHeight / 2;
    standardPicRect.right = standardPicRect.left + kViewWidth;
    standardPicRect.bottom = standardPicRect.top + kViewHeight;

    introTextID = -1;
    for (i = 0; i < 4; i++)
        introPictID[i] = -1;

    creatingPilotFile = 0;
    majorPrefsChange = 0;
}
