// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// the distance, the road number and the name of the road
#include "road.hpp"

namespace hud {
void Road::remaining(const Step& p) {
    float edge_ = right;
    if (p.metres <= near) {
        const float left_over = float(base - top) * p.metres / near;
        box(edge_ - 4, top, edge_, base, unlit);
        box(edge_ - 4, base - left_over, edge_, base, white);
        edge_ -= 9;
    }
    static const unsigned short dash[] = {0x2013};
    const bool known = p.text_n > 0;
    const float unit = known ? Sheet::measure(p.unit, p.unit_n, small) : 0;
    if (known) f_.letters(p.unit, p.unit_n, edge_ - unit, base, small);
    f_.spread(white);
    const unsigned short* text = known ? p.text : dash;
    const int n = known ? p.text_n : 1;
    f_.letters(text, n, edge_ - unit - 3 - Sheet::measure(text, n, large), base, large);
    f_.spread(white);
}

int Road::plate_of(const Step& p, unsigned short* written, int& n) {
    const unsigned short* s = p.road;
    int i = 0;
    n = 0;
    if (p.road_n > 1 && s[0] == 'S' && (s[1] == 'S' || s[1] == 'P' || s[1] == 'R')) i = 2;
    else if (p.road_n && (s[0] == 'A' || s[0] == 'E')) i = 1;
    else return 0;
    for (int k = 0; k < i; ++k) written[n++] = s[k];
    if (i < p.road_n && s[i] == ' ') ++i;
    const int digits = i;
    for (; i < p.road_n && s[i] >= '0' && s[i] <= '9' && n < 8; ++i) written[n++] = s[i];
    return i > digits && (i == p.road_n || s[i] == ' ' || s[i] == '/') ? i : 0;
}

void Road::road_name(const Step& p, bool brief) {
    enum { row = 108 };
    unsigned short written[12], text[longest_road + 1];
    int n = 0, from = plate_of(p, written, n), count = 0;
    float x = margin;
    if (from) {
        const float width = ceilf(Sheet::measure(written, n, plate)) + 6;
        box(x, row - 10, x + width, row + 1, written[0] == 'S' ? blue : green);
        f_.letters(written, n, x + width / 2 - Sheet::measure(written, n, plate) / 2, row - 1, plate);
        f_.spread(white);
        x += width + 5;
        while (from < p.road_n && (p.road[from] == ' ' || p.road[from] == '/')) ++from;
    }
    for (; from < p.road_n; ++from) text[count++] = p.road[from];
    const float room = (right - x) * (brief ? 0.6f : 1);
    bool cut = false;
    while (count > int(cut) && Sheet::measure(text, count, small) > room) {
        count -= cut ? 2 : 1;
        while (count > 0 && (text[count - 1] == ' ' || text[count - 1] == '/')) --count;
        text[count++] = 0x2026;
        cut = true;
    }
    f_.letters(text, count, x, row, small);
    f_.spread(white);
}
}
