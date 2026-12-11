/* shopitems.h -- item numbers of the outfitter 1002, the shipyard 1004 and the ship info 1005 / 1019 */
#pragma once

namespace OutfitItem {              /* DITL 1002 */
constexpr short kDone = 1;
constexpr short kMap = 2;
constexpr short kSell = 4;
constexpr short kGrid = 5;
constexpr short kDesc = 6;          /* the wheel scrolls it */
constexpr short kBuy = 7;
constexpr short kPicture = 8;       /* the selected outfit's */
constexpr short kOffer = 8;         /* a mission offer falls due */
constexpr short kPrice = 9;         /* price and stats */
constexpr short kScrollUp = 10;
constexpr short kScrollDown = 11;
constexpr short kMissions = 13;
}

namespace ShipyardItem {            /* DITL 1004 */
constexpr short kBuy = 1;           /* buy, or hire an escort */
constexpr short kMap = 3;
constexpr short kPlayerInfo = 4;
constexpr short kGrid = 5;
constexpr short kDesc = 6;
constexpr short kDone = 7;
constexpr short kPicture = 8;       /* the selected ship's movie or still */
constexpr short kOffer = 8;         /* a mission offer falls due, when buying */
constexpr short kPrice = 9;
constexpr short kInfo = 10;         /* opens the ship info dialog */
constexpr short kMissions = 11;
constexpr short kScrollUp = 12;
constexpr short kScrollDown = 13;
}

namespace ShipInfoItem {            /* DITL 1005, 1019 (with a picture) */
constexpr short kDone = 1;
constexpr short kPlayerInfo = 2;
constexpr short kTitle = 3;
constexpr short kMap = 4;
constexpr short kStats = 5;
constexpr short kMissions = 6;
constexpr short kPicture = 7;       /* 1019 */
constexpr short kWeapons = 8;       /* 1019 */
}
