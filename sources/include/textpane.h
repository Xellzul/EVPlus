/* textpane.h -- wrapped text shown in a box and scrolled within it */
#pragma once
#include <string>
#include "macport.h"

struct TextPane {
    std::string text;
    Rect dest = {};             /* the text's box; its top rises above view.top as it scrolls */
    Rect view = {};             /* the box it shows in */
    int32_t height = 0;         /* wrapped height in the measured style */

    TextPane() = default;
    explicit TextPane(const Rect &box) : dest(box), view(box) {}                    /* 0x004bcd90 */
    void Measure(const TextLayout::Font &font, const PixMap &pix);    /* height for view's width; 0x004bce10 */
    /* scrolled by dv, clamped so the last line cannot rise above view.bottom nor the first drop below view.top */
    void PinScroll(int dv);                                                         /* 0x004bce90 */
};
