/* baritems.h -- item numbers of the bar 1013 / 1021 (with a picture), the news 1014 and the race 1023 */
#pragma once

namespace BarItem {                 /* DITL 1013, 1021 */
constexpr short kLeave = 1;
constexpr short kRace = 2;          /* gamble */
constexpr short kNews = 3;
constexpr short kSpare1 = 4;        /* a dim placeholder button */
constexpr short kHire = 5;
constexpr short kSpare2 = 6;        /* a dim placeholder button */
constexpr short kOffer = 6;         /* a mission offer falls due */
constexpr short kDesc = 7;
constexpr short kPortrait = 8;      /* 1021 */
constexpr short kMap = 8;           /* the map quick key */
constexpr short kPlayerInfo = 9;
constexpr short kMissions = 10;
}

namespace NewsItem {                /* DITL 1014, empty: the filter reports it */
constexpr short kDone = 1;
}

namespace RaceItem {                /* DITL 1023; its buttons are items 1..n in slot order */
constexpr short kDone = 1;
constexpr short kHelp = 2;
constexpr short kFirstRacer = 3;    /* one per racer */
}
