/* commitems.h -- item numbers of the comm dialogs: ship comm 1007, haggle 1008, planet comm 1009, plunder 1011,
   escort 1022 */
#pragma once

namespace CommItem {                /* DITL 1007; a click reports slot + 1 */
constexpr short kClose = 1;
constexpr short kRequest = 2;       /* assist, beg or release */
constexpr short kQuietGreet = 2;    /* greet, in kRequest's place, for a ship that won't talk */
constexpr short kGreet = 3;
constexpr short kQuietRequest = 4;  /* the hidden request button's box for a ship that won't talk */
constexpr short kResponse = 10;
constexpr short kPicture = 11;
constexpr short kShipInfo = 12;
}

namespace EscortItem {              /* DITL 1022; a click reports slot + 1 */
constexpr short kClose = 1;
constexpr short kRelease = 2;
constexpr short kUpgrade = 3;
constexpr short kSell = 4;
constexpr short kStatus = 10;       /* the upgrade or sale on landing */
constexpr short kPicture = 11;
constexpr short kShipInfo = 12;
}

namespace PlanetCommItem {          /* DITL 1009; a click reports slot + 1 */
constexpr short kClose = 1;
constexpr short kGreet = 2;         /* greet, or offer a bribe */
constexpr short kDemand = 3;        /* demand tribute, or release the planet */
constexpr short kResponse = 4;
constexpr short kPicture = 5;
constexpr short kPlanetInfo = 6;
}

namespace HaggleItem {              /* DITL 1008; a click reports slot + 1 */
constexpr short kAccept = 1;
constexpr short kCounter = 2;       /* lower the price, or demand more */
constexpr short kText = 3;
}

namespace PlunderItem {             /* DITL 1011 */
constexpr short kLeave = 1;
constexpr short kCargo = 2;
constexpr short kCredits = 3;
constexpr short kAmmo = 4;
constexpr short kText = 5;
constexpr short kFuel = 6;          /* labelled Energy */
constexpr short kCapture = 7;
}
