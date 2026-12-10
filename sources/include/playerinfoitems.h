/* playerinfoitems.h -- item numbers of the player info dialog, DITL 1017 */
#pragma once

namespace PlayerInfoItem {          /* DITL 1017; page n's button is item n + 1 */
constexpr short kDone = 1;
constexpr short kGeneral = 2;
constexpr short kCargo = 3;
constexpr short kExtras = 4;
constexpr short kHonors = 5;
constexpr short kFirstPage = 2;     /* kGeneral */
constexpr short kLastPage = 5;      /* kHonors */
constexpr short kText = 6;          /* the page's text box */
constexpr short kJettison = 7;
}
