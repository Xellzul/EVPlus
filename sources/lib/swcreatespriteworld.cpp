/* swcreatespriteworld.cpp -- SWCreateSpriteWorld (win 0x00477640, donor SpriteWorld.c line 117), its resize and dispose. Notes: Research/notes/swcreatespriteworld.md */
#include "burger.h"
#include "spriteworld.h"


void SWCreateSpriteWorld(SpriteWorldRec **spriteWorldP, const Rect &viewRect)
{
    SpriteWorldRec *tempSpriteWorldP;

    tempSpriteWorldP = (SpriteWorldRec *)AllocAPointer(sizeof(SpriteWorldRec));
    tempSpriteWorldP->windRect = viewRect;
    tempSpriteWorldP->fastBlit = 1;
    *spriteWorldP = tempSpriteWorldP;
}

/* The world's space view has a new size. */
void SWResizeSpriteWorld(SpriteWorldPtr spriteWorldP, const Rect &viewRect)
{
    spriteWorldP->windRect = viewRect;
}

/* A world from SWCreateSpriteWorld freed, its layers' sprites already gone; *spriteWorldP becomes NULL. */
void SWDisposeSpriteWorld(SpriteWorldPtr *spriteWorldP)
{
    if (*spriteWorldP == NULL)
        return;
    DeallocAPointer(*spriteWorldP);
    *spriteWorldP = NULL;
}
