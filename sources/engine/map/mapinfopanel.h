/* mapinfopanel.h -- the map dialog's two text panels: the selected system and the route */
#pragma once
#include <string>
#include "painter.h"

/* draws both panels for selSystem on the load page; values continue on the pen after their labels */
class MapInfoPanel {
public:
    explicit MapInfoPanel(UI::Painter &load) : load(load) {}

    void Draw();

private:
    void GateHint(const Rect &info);
    void Ports(short sel, const Rect &info, const Rect &route);
    void Hazards(short sel, const Rect &info);
    std::string HazardsText(short sel);
    void Date(const Rect &info);
    void RouteStatus(const Rect &route);
    void SystemFacts(short sel, const Rect &route);
    void Government(short sel, const Rect &route);
    void LegalStatus(short sel, const Rect &route);
    short Goods(short sel, const Rect &route);
    void Services(short sel, const Rect &route, short goodsExtra);
    void UnknownOrId(short sel);

    UI::Painter &load;
};
