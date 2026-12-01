/* spriteblend.cpp -- SpriteBlend::Of: how a sprite is blended, from its translucency and tint (the original
   BlitPixieTranslucentCopy's set-up). Notes: Research/notes/blitpixietranslucentcopy.md */
#include "spriteworld.h"

SpriteBlend SpriteBlend::Of(const SpriteRec &sprite)
{
    SpriteBlend blend = {};
    bool tinted = sprite.tintRed != 32 || sprite.tintGreen != 32 || sprite.tintBlue != 32;

    if (sprite.translucency <= 0 && sprite.tintMode <= 0 && !tinted)
        blend.kind = Kind::Plain;
    else if (!tinted && sprite.translucency == 32 && sprite.tintMode == 0)
        blend.kind = Kind::AddOver;
    else if (sprite.translucency < 64)
        blend.kind = Kind::Translucent;
    else
        blend.kind = Kind::Hidden;

    blend.alpha = sprite.translucency;
    blend.biasColor = (sprite.tintColor << 16 & 0xffff0000) | (sprite.tintColor & 0xffff);
    blend.overBias = 32 - sprite.tintMode;

    // BUG (all versions): `x != 0 ? x : 0' is no clamp -- when alpha > tint + 32 the value goes negative,
    // passes the unsigned `> 32' test below and gives garbage over/alpha values instead of 0
    uint32_t red = sprite.tintRed + 32 - blend.alpha != 0 ? sprite.tintRed + 32 - blend.alpha : 0;
    uint32_t green = sprite.tintGreen + 32 - blend.alpha != 0 ? sprite.tintGreen + 32 - blend.alpha : 0;
    uint32_t blue = sprite.tintBlue + 32 - blend.alpha != 0 ? sprite.tintBlue + 32 - blend.alpha : 0;

    blend.alphaR = red;
    blend.alphaG = green;
    blend.alphaB = blue;
    if (red > 32) {
        blend.overR = Pixel::ScaleRedPair(Pixel::kRedPair, red - 32);
        blend.alphaR = 32;
    }
    if (green > 32) {
        blend.overG = Pixel::ScaleGreenPair(Pixel::kGreenPair, green - 32);
        blend.alphaG = 32;
    }
    if (blue > 32) {
        blend.overB = Pixel::ScaleBluePair(Pixel::kBluePair, blue - 32);
        blend.alphaB = 32;
    }
    return blend;
}
