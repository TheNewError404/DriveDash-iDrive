// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// one side of the page around its chart: the result, three notes, a badge, the road's slope and the last three runs
#ifndef APPS_MY_DASHBOARD_CHRONO_WING_HPP
#define APPS_MY_DASHBOARD_CHRONO_WING_HPP
#include "apps/my-dashboard/chrono/chart.hpp"

namespace chrono {
// the wedge rises or falls as the road does from left to right; x is the centre of both
inline void draw_slope(Pen& pen, float x, float base, int slope, Font font, bool bad, float fade = 0) {
    Word figure(slope > 0 ? "+" : "");
    figure.fixed(slope, 10, 1);
    const float left = x - (34 + 9 + Pen::number_wide(font, figure.text) + 6 + Pen::wide(n24, "%")) / 2;
    const unsigned tone = mix(bad ? amber : road, night, fade);
    const float high = slope ? 17 : 5;
    const Point up[] = {{left, base}, {left + 34, base}, {left + 34, base - high}};
    const Point down[] = {{left, base}, {left + 34, base}, {left, base - high}};
    if (slope) pen.polygon(slope > 0 ? up : down, 3, tone);
    else pen.canvas.box(left, base - high, 34, high, tone);
    pen.figure(left + 43, base, figure.text, font, "%", n24, mix(bad ? amber : white, night, fade), from_left,
               mix(grey, night, fade));
}

class WingArt {
public:
    WingArt(Pen& pen, const Wing& wing, bool brake)
        : pen_(pen), wing_(wing), brake_(brake), left_(brake ? wing_other : page_left), fade_(wing.awake ? 0 : 0.5f) {}

    void draw() {
        Chart(pen_, wing_, brake_).draw();
        head();
        notes();
        for (int i = 0; i < 2; ++i)
            pen_.text(left_ + wing_width / 2, 214 + 34 * i, wing_.hints[i].text, n30, dim(grey), centred);
        pen_.text(left_, 342, wing_.first.text, n28, dim(grey));
        pen_.text(left_ + wing_width - 3, 342, wing_.last.text, n28, dim(grey), from_right);
        if (wing_.slope != none)
            draw_slope(pen_, left_ + wing_width / 2, 342, wing_.slope, b36, wing_.slope_bad, fade_);
        three();
    }

private:
    unsigned dim(unsigned color) const { return mix(color, night, fade_); }

    void head() {
        const float x = brake_ ? page_right : page_left;
        const Anchor anchor = brake_ ? from_right : from_left;
        pen_.text(x, 28, wing_.title.text, n30, dim(grey), anchor);
        if (!wing_.value.empty())
            pen_.figure(x, 110, wing_.value.text, b96, wing_.unit.text, n40, dim(white), anchor, dim(grey));
    }

    void notes() {
        const float name = brake_ ? wing_other : page_left + 176, right = name + (brake_ ? 141 : 127);
        for (int i = 0; i < places; ++i) {
            const Note& n = wing_.notes[i];
            const float base = 28 + 41 * i;
            pen_.text(name, base, n.name.text, n30, dim(n.color == white ? unsigned(grey) : n.color));
            pen_.number(right, base, n.value.text, b38, dim(n.color));
            pen_.text(right + 6, base, n.unit.text, n24, dim(grey));
        }
        if (wing_.badge.empty()) return;
        const float wide = wing_width - 179;
        pen_.bar(name, 80, wide - 9, 37, 9, dim(wing_.badge_color));
        const unsigned color = wing_.badge_color == amber ? 0x1b1204 : unsigned(white);
        pen_.text(name + wide / 2, 108, wing_.badge.text, n30, dim(color), centred);
    }

    void three() {
        if (wing_.three[0].empty()) return;
        pen_.text(left_, 388, "Last 3", n30, dim(grey));
        const float first = left_ + wing_width - 8 - Pen::wide(n26, wing_.three_unit.text);
        for (int i = 0; i < places; ++i) {
            const float right = first - (places - 1 - i) * 91;
            if (wing_.three[i].empty()) continue;
            pen_.number(right, 388, wing_.three[i].text, b42, dim(wing_.three_color[i]));
            pen_.text(right + 5, 388, wing_.three_unit.text, n26, dim(grey));
        }
    }

    Pen& pen_;
    const Wing& wing_;
    const bool brake_;
    const int left_;
    const float fade_;
};
}
#endif
