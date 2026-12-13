/* throws.hpp -- EV_THROWS marks an engine function that throws: legacy code, built without exceptions, cannot
   call it and goes through a bridge */
#pragma once

#if defined(__cpp_exceptions)
#define EV_THROWS
#else
#define EV_THROWS __attribute__((unavailable("throws: call it through a bridge")))
#endif
