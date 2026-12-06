/* swcreatepixelsfrompictresource.cpp -- SWCreatePixelsFromPictResource (win 0x00478f30, donor SpriteWorldUtils.c line 356). Notes: Research/notes/swcreatepixelsfrompictresource.md */
/* The error arm is a flat resNotFound, -192. */
#include "spriteworld.h"



// FUNCTION: EVNOVA 0x00478f30
// MAC: _SWCreateGWorldFromPictResource i386 0x000a7f51 ppc 0x000b2d8c
short SWCreatePixelsFromPictResource(SpriteWorldPtr destSpriteWorld,
                                     PixMapPtr *pictPixP,
                                     short pictResID)
{
    short err = noErr;
    PicHandle newPictH;

    newPictH = GetPicture(pictResID);

    if (newPictH != 0) {
        SWCreatePixelsFromPict(destSpriteWorld, pictPixP, newPictH);

        QDReleaseResource(newPictH);
    } else {
        err = resNotFound;
    }


    return err;
}
