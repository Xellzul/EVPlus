/* missionitems.h -- item numbers of the mission dialogs: mission computer 1006, mission info 1012, single mission
   1016 / 1020 (with a picture) */
#pragma once

namespace MissionItem {             /* DITL 1006 */
constexpr short kAccept = 1;
constexpr short kList = 2;
constexpr short kScroll = 3;        /* the strip right of the list, its scroll bar's place */
constexpr short kBriefing = 4;
constexpr short kTitle = 5;
constexpr short kMap = 6;
constexpr short kDone = 7;
constexpr short kCaption = 8;
constexpr short kPlayerInfo = 9;
constexpr short kMissions = 10;
constexpr short kDate = 11;
}

namespace MissionInfoItem {         /* DITL 1012 */
constexpr short kDone = 1;
constexpr short kList = 2;
constexpr short kCaption = 3;
constexpr short kBriefing = 4;
constexpr short kAbort = 5;
constexpr short kMap = 6;
constexpr short kDate = 7;
}

/* DrawMissionBriefing serves both dialogs with one number */
static_assert(MissionItem::kBriefing == MissionInfoItem::kBriefing, "one briefing item");

namespace SingleMissionItem {       /* DITL 1016, 1020 */
constexpr short kAccept = 1;
constexpr short kRefuse = 2;
constexpr short kText = 3;          /* the briefing */
constexpr short kMap = 4;
constexpr short kPlayerInfo = 5;
constexpr short kLoneAccept = 6;    /* the accept button's box when the mission can't be refused */
constexpr short kMissions = 7;
constexpr short kPicture = 8;       /* 1020 */
constexpr short kScrollUp = 9;
constexpr short kScrollDown = 10;
}
