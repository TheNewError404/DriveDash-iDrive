// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// while a run goes on: a ring of speed around its time or its way, with the distance from the best one
#ifndef APPS_MY_DASHBOARD_CHRONO_RING_HPP
#define APPS_MY_DASHBOARD_CHRONO_RING_HPP
#include "apps/my-dashboard/chrono/wing.hpp"

namespace chrono {
enum { ring_segments = 52, middle = 199, outer = 149, inner = 115 };

class Ring {
public:
    Ring(Pen& pen, const Centre& centre) : pen_(pen), now_(centre) {}

    // two rows of segments, their end white
    void draw() {
        const Palette t = palette(now_.mode == braking);
        const float start = 150, step = 240.0f / ring_segments;
        Point p[10];
        pen_.shine(4);
        for (int i = 0; i < now_.lit; ++i) {
            const float a = start + i * step;
            pen_.lit(p, Pen::sector(p, page_middle, middle, inner, outer, a, a + step - 1.2f));
        }
        pen_.glow(t.glow, 13, 0.5f);
        for (int i = 0; i < ring_segments; ++i) {
            const float share = float(i) / (now_.lit ? now_.lit : 1), a = start + i * step, b = a + step - 1.2f;
            const unsigned on = mix(t.glow, t.bright, share * root(share));
            const unsigned color = i < now_.lit ? on : unsigned(unlit);
            const bool tip = i == now_.lit - 1;
            pen_.polygon(p, Pen::sector(p, page_middle, middle, inner, inner + 14, a, b),
                         tip ? unsigned(white) : mix(color, night, 0.4f));
            const int n = Pen::sector(p, page_middle, middle, inner + 18, outer, a, b);
            pen_.polygon(p, n, tip ? unsigned(white) : color);
        }
        texts();
    }

private:
    void texts() {
        const float words = Pen::wide(n26, now_.lead.text) + 8, unit = 6 + Pen::wide(n24, now_.gap_unit.text);
        const float left = page_middle - (words + Pen::number_wide(b38, now_.gap.text) + unit) / 2;
        pen_.text(left, 143, now_.lead.text, n26, grey);
        pen_.figure(left + words, 143, now_.gap.text, b38, now_.gap_unit.text, n24, now_.gap_color);
        pen_.figure(page_middle, 243, now_.value.text, b118, now_.unit.text, n38, white, centred);
        pen_.figure(page_middle, 296, now_.below.text, b42, now_.below_unit.text, n28, white, centred);
    }

    Pen& pen_;
    const Centre& now_;
};
}
#endif
