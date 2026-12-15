#pragma once

/// throws: legacy code (no exceptions) calls it through sources/bridge/

#if defined(__cpp_exceptions)
#define EV_THROWS
#else
#define EV_THROWS __attribute__((unavailable("throws: call it through a bridge")))
#endif
