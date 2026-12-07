/* targetcontainer.cpp -- the TargetContainer wrapper around a port that draws through its GPU target (win 0x0046f920). Notes: Research/notes/targetcontainer.md */
#include "render.h"
#include "canvas.h"


/* a container of `bounds' whose port draws through its GPU target */
void CreateTargetContainer(TargetContainer *container, const Rect &bounds)
{
    container->port = UI::Canvas::NewTargetPort(bounds);
    container->bounds = bounds;
}

// FUNCTION: EVNOVA 0x0046f920
// MAC: _DisposeGWorldContainer i386 0x000a4669 ppc 0x000b0194
void DisposeTargetContainer(TargetContainer *container)
{
    if (container->port != NULL) {
        DisposePort(container->port);
        container->port = NULL;
    }
}
