/* hyperroute.h -- the player's hyper route (the global hyperRoute[]) as the map edits it */
#pragma once

/* what a shift-click did besides any cut: nothing, appended sys, or would have appended it to a full route */
enum class RouteEdit : unsigned char { None, Appended, Full };

/* hyperRoute[]: [0] the start, then the hops, -1 after the last; len is cached on open, Clear and shift-click */
class HyperRoute {
public:
    static void Compact();
    static void Spool();
    static void Cue();

    void Measure();
    void Clear();
    bool HasHops() const;
    RouteEdit Edit(short sys);

    short Len() const { return len; }

private:
    short len = 1;
};
