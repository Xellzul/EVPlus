/* mainmenuitems.h -- item numbers of the main menu's dialogs: New Pilot 3101 / 3102, key bindings 4002 */
#pragma once

namespace NewPilotItem {            /* DITL 3101, 3102 */
constexpr short kOk = 1;
constexpr short kCancel = 2;
constexpr short kStrictPlay = 4;
constexpr short kFirstNameField = 8;    /* the name fields follow it */
constexpr short kGenderPopup = 11;
constexpr short kCharPopup = 13;        /* shown in 3101, off-dialog in 3102 */
}

namespace KeyPrefsItem {            /* DITL 4002's layout, built in code */
constexpr short kOk = 1;
constexpr short kCancel = 2;
constexpr short kDefault = 3;
constexpr short kPanel = 4;
constexpr short kFirstBinding = 5;      /* one per binding row */
}
