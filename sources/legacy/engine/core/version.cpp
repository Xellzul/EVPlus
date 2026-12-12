/* version.cpp -- the build's version (cmake/version.cmake, Docs/Releasing.md) */
#include "buildversion.h"
#include "evplus_version.h"

const char *BuildVersion(void)
{
    return EVPLUS_VERSION;
}
