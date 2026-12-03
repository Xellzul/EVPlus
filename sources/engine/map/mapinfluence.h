/* mapinfluence.h -- the map's border grid */
#pragma once
#include "painter.h"

void ClearMapInfluence(void);
void RefineMapInfluence(void);
void DrawMapInfluence(UI::Painter &p, Rect bounds);
