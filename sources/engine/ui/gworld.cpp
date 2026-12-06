/* gworld.cpp -- the GWorldContainer wrapper around a port that draws through its GPU target (win 0x0046f920). Notes: Research/notes/gworld.md */
#include "render.h"
#include "canvas.h"


/* a container of `bounds' whose port has no pixels and draws through its GPU target */
void CreateTargetContainer(GWorldContainer *gwc, const Rect &bounds)
{
    gwc->world = UI::Canvas::NewTargetPort(bounds);
    gwc->bounds = bounds;
}

// FUNCTION: EVNOVA 0x0046f920
// MAC: _DisposeGWorldContainer i386 0x000a4669 ppc 0x000b0194
void DisposeGWorldContainer(GWorldContainer *gwc)
{
    if (gwc->world != NULL) {
        DisposeGWorld(gwc->world);
        gwc->world = NULL;
    }
}
