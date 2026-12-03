/* hyperroute.h -- the player's hyper route (the global hyperRoute[]) as the map edits it */
#pragma once

/* hyperRoute[]: [0] the start, then the hops, -1 after the last; len is cached on open, Clear and shift-click */
class HyperRoute {
public:
    static void Compact();
    static void Spool();
    static void Cue();

    void Measure();
    void Clear();
    bool HasHops() const;
    bool Edit(short sys);

    short Len() const { return len; }

private:
    short len = 1;
};
