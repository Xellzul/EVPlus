/* burgersavefile.cpp -- BurgerLib MMMemoryGeneric's cleared allocators. Notes: Research/notes/burgersavefile.md */

#include "burger.h"

/* AllocAPointerClear (BurgerLib MMMemoryGeneric): AllocAPointer's blocks start zeroed already. */
// FUNCTION: EVNOVA 0x004f29c0
void *AllocAPointerClear(uint32_t size)
{
    return AllocAPointer(size);
}
