/* loadintfres.cpp -- LoadIntfResource (win 0x004cda50), the status-bar-panel loader called once from EnterGameFromMainScreen. Notes: Research/notes/loadintfres.md */

#include "shipobj.h"
#include "resources.h"
#include "gameconst.h"
#include "render.h"
#include "painter.h"


#define kIntfRec ((IntfRec *)*intfFileHand)

#define GovtInterfaceID(g) \
    if (govtData[g].interfaceID >= kFirstResourceID) \
        id = govtData[g].interfaceID

#define CopyStatusRect(n, area) \
    p = &((IntfRec *)*rec)->area; \
    statusOffRect[n] = *p

/* the status bar's picture into statusOffPort, over black */
static void DrawStatusPicture(PicHandle pict)
{
    UI::Painter status{UI::Surface(statusOffPort)};
    Rect pictRect;

    status.Fill(statusOffPort.bounds, rgbBlack);
    QDGetPictureBounds(pict, &pictRect);
    OffsetRect(&pictRect, -pictRect.left, -pictRect.top);
    OffsetRect(&pictRect, -statusOffPort.bounds.left, -statusOffPort.bounds.top);
    status.Picture(pict, pictRect);
}

// FUNCTION: EVNOVA 0x004cda50
// MAC: _LoadIntfResource i386 0x000735f2 ppc 0x0007c470
void LoadIntfResource(void)
{
    short type;
    short id;
    short picID;
    PicHandle pict;
    Rect *p;
    Handle rec;
    IntfRec **rec2;
    char fontName[256];

    id = kFirstResourceID;
    type = shipData->type;
    if (type >= 0 && type < kMaxShipTypes) {
        if (shipClass[type].inherentGovtB != -1) {
            GovtInterfaceID(shipClass[type].inherentGovtB);
        } else if (shipClass[type].inherentGovt != -1) {
            GovtInterfaceID(shipClass[type].inherentGovt);
        }
    }
    if (id != lastIntfResourceID) {
    intfFileHand = GetResource(kIntfType, id);
    if (intfFileHand != NULL) {
        LockAHandle(intfFileHand);

        statusColor[0] = RGBColor::FromRGB24(kIntfRec->brightText.rgb);
        statusColor[1] = RGBColor::FromRGB24(kIntfRec->dimText.rgb);
        statusColor[2] = RGBColor::FromRGB24(kIntfRec->brightRadar.rgb);
        statusColor[3] = RGBColor::FromRGB24(kIntfRec->dimRadar.rgb);
        statusColor[4] = RGBColor::FromRGB24(kIntfRec->shieldColor.rgb);
        statusColor[5] = RGBColor::FromRGB24(kIntfRec->armorColor.rgb);
        statusColor[6] = RGBColor::FromRGB24(kIntfRec->fuelFull.rgb);
        statusColor[7] = RGBColor::FromRGB24(kIntfRec->fuelPartial.rgb);

        rec = intfFileHand;
        CopyStatusRect(0, radarArea);
        CopyStatusRect(1, shieldArea);
        CopyStatusRect(2, armorArea);
        CopyStatusRect(3, fuelArea);
        CopyStatusRect(4, navArea);
        CopyStatusRect(5, weapArea);
        CopyStatusRect(6, targArea);
        CopyStatusRect(7, cargoArea);

        strcpy(fontName, ((IntfRec *)*rec)->statusFont);
        CtoPstr(fontName);
        GetFNum((StringPtr)fontName, &statusFontID);

        rec2 = (IntfRec **)intfFileHand;
        statusFontSize[0] = FontSizeFromData((*rec2)->statFontSize[0]);
        statusFontSize[1] = FontSizeFromData((*rec2)->statFontSize[1]);

        picID = (*rec2)->statusBkgnd;
        if (picID < kFirstResourceID)
            picID = kFirstResourceID;

        ReleaseResource(intfFileHand);
    } else {
        picID = kFirstResourceID;
    }

    pict = GetPicture(picID);
    if (pict != NULL) {
        DrawStatusPicture(pict);
        QDReleaseResource(pict);
        RedrawStatus(1);
    }
    lastIntfResourceID = id;
    }
}

