/* hyperroute.h -- the player's hyper route */
#pragma once

#include <array>

constexpr short kMaxHyperRoute = 32;    /* jumps a route can hold */

/* what a shift-click in the map did to the route */
enum class RouteEdit : unsigned char {
    None,       /* nothing added, the route may have been cut */
    Appended,   /* the system was added at the end */
    Full        /* the system would have been added, but the route has no room */
};

/* the systems still to jump to, in order */
class HyperRoute {
public:
    void Spool();
    void Cue();

    void Clear();
    void RemapUnloaded();
    RouteEdit Edit(short sys);

    bool HasJumps() const { return count > 0; }
    /* the next jump's system, -1 when none */
    short Next() const { return count > 0 ? systems[0] : -1; }
    /* the last jump's system; the route must not be empty */
    short Last() const { return systems[count - 1]; }
    short Count() const { return count; }
    short At(short i) const { return systems[i]; }

private:
    std::array<short, kMaxHyperRoute> systems{};
    short count = 0;
};

extern HyperRoute hyperRoute;
