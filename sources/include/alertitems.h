/* alertitems.h -- item numbers of the alert dialogs: Notification 3000, Text Input 3001, YesNo 3002, quantity 1003 */
#pragma once

namespace AlertItem {               /* DITL 3000 */
constexpr short kOk = 1;
constexpr short kText = 3;
}

namespace InputItem {               /* DITL 3001 */
constexpr short kOk = 1;
constexpr short kPrompt = 3;
constexpr short kField = 5;         /* the edit field */
constexpr short kCancel = 6;
}

namespace YesNoItem {               /* DITL 3002 */
constexpr short kOk = 1;
constexpr short kText = 3;
constexpr short kCancel = 5;
}

namespace QtyItem {                 /* DITL 1003 */
constexpr short kOk = 1;            /* titled Buy, Sell or Bet */
constexpr short kCaption = 2;       /* "how many" */
constexpr short kField = 3;         /* the edit field */
constexpr short kCancel = 4;
}
