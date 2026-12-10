/* mapitems.h -- item numbers of the galaxy map 2000 and the System Finder 3005 */
#pragma once

namespace MapItem {                 /* DITL 2000 */
constexpr short kDone = 1;
constexpr short kInfo = 2;          /* the selected system's panel */
constexpr short kPicture = 3;       /* the map itself */
constexpr short kZoomOut = 4;
constexpr short kZoomIn = 5;
constexpr short kRoute = 6;         /* the destination and route panel */
constexpr short kCursor = 7;
constexpr short kClearRoute = 8;
constexpr short kBorders = 9;
constexpr short kSearch = 10;
}

namespace SearchItem {              /* DITL 3005 */
constexpr short kFind = 1;
constexpr short kCancel = 3;
constexpr short kText = 5;          /* the edit field */
}
