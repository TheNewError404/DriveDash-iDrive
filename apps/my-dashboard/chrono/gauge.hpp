// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// between the two sides: the car's speed and slope, and the force on each side of the body with a ball
#ifndef APPS_MY_DASHBOARD_CHRONO_GAUGE_HPP
#define APPS_MY_DASHBOARD_CHRONO_GAUGE_HPP
#include "apps/my-dashboard/chrono/ring.hpp"

namespace chrono {
class Gauge {
public:
    Gauge(Pen& pen, const Centre& centre) : pen_(pen), now_(centre) {}

    void draw() {
        if (now_.mode == idle) force();
        else Ring(pen_, now_).draw();
        pen_.figure(page_middle, 40, now_.speed.text, b54, speed_unit, n30, white, centred);
        if (now_.slope != none)
            draw_slope(pen_, page_middle, 390, now_.slope, b46, now_.slope > 15 || now_.slope < -15);
    }

private:
    enum { one_g = 48, full_g = 1200, thick = 15, cells = 17, half = cells / 2 };
    enum Side { front, rear, left, right, sides };

    static int angle(int side) {
        static const short all[] = {270, 90, 180, 0};
        return all[side];
    }
    static Palette tones(int side) {
        const Palette corner = {0xdfe8f2, 0x7f95ad, 0x33435a};
        return side == front ? palette(true) : side == rear ? palette(false) : corner;
    }

    int force_on(int side) const {
        const int value = side <= rear ? now_.along : now_.across;
        if (value == none) return 0;
        return (side == front || side == right) == (value > 0) ? abs_(value) : 0;
    }
    static float level(int force) { return float(force) / full_g * (half + 1); }

    int cell(Point* p, int side, int i) const {
        const float step = 80.0f / cells, gap = 0.58f, start = angle(side) - 40 + i * step;
        return Pen::sector(p, page_middle, middle, outer - thick, outer, start + gap, start + step - gap);
    }

    void force() {
        Point p[10];
        for (int side = 0; side < sides; ++side) {
            pen_.shine(4);
            for (int i = 0; i < cells; ++i)
                if (level(force_on(side)) - abs_(i - half) > 0.3f) pen_.lit(p, cell(p, side, i));
            pen_.glow(tones(side).glow, 10, 0.65f);
        }
        for (int side = 0; side < sides; ++side) quarter(side);
        ball();
        numbers();
    }

    // lit from its middle outwards; the most of this drive stays behind, dark
    void quarter(int side) {
        Point p[10];
        const Palette t = tones(side);
        const float now = level(force_on(side)), most = level(now_.most[side]);
        for (int i = 0; i < cells; ++i) {
            const int far = abs_(i - half);
            const float share = now - far, part = share < 0 ? 0 : share > 1 ? 1 : share;
            const float reach = (far + 1) / (now > 1 ? now : 1);
            unsigned color = mix(unlit, mix(t.glow, t.bright, reach < 1 ? reach : 1), part);
            if (part <= 0 && far < most - 0.5f) color = mix(t.glow, night, side <= rear ? 0.72f : 0.6f);
            pen_.polygon(p, cell(p, side, i), color);
        }
    }

    // thin rings at half a g and at one, and the ball with where it came from
    void ball() {
        Canvas& c = pen_.canvas;
        c.ring(page_middle, middle, one_g / 2, 1.5f, 0x2b3a50);
        c.ring(page_middle, middle, one_g, 1.75f, 0x4b5e78);
        c.box(page_middle - one_g, middle - 0.75f, 2 * one_g, 1.5f, 0x2b3a50);
        c.box(page_middle - 0.75f, middle - one_g, 1.5f, 2 * one_g, 0x2b3a50);
        const int last = 4, cuts = 8;
        for (int i = 0; i < last * cuts; ++i) {
            const float part = float(i) / (last * cuts), k = float(i % cuts) / cuts;
            const int *a = now_.trail[i / cuts], *b = now_.trail[i / cuts + 1];
            c.disc(place(page_middle, a[1] + (b[1] - a[1]) * k), place(middle, -a[0] - (b[0] - a[0]) * k),
                   1.2f + 3 * part, mix(0x1d4f9c, light, part));
        }
        const float x = place(page_middle, now_.trail[last][1]), y = place(middle, -now_.trail[last][0]);
        pen_.shine(2);
        pen_.lit(x - 9, y - 9, 18, 18);
        pen_.glow(light, 9, 1);
        c.disc(x, y, 9, white);
    }
    // a ball beyond the numbers would cover them
    static float place(int centre, float force) {
        const float limit = 1400;
        return centre + (force > limit ? limit : force < -limit ? -limit : force) / 1000 * one_g;
    }

    void numbers() {
        const int edge = outer - thick;
        const float x[] = {page_middle, page_middle, page_middle - edge + 5, page_middle + edge - 5};
        const float base[] = {middle - edge + 42, middle + edge - 12, middle + 13, middle + 13};
        static const Anchor anchor[] = {centred, centred, from_left, from_right};
        for (int side = 0; side < sides; ++side) {
            const int force = force_on(side);
            const bool blank = (side <= rear ? now_.along : now_.across) == none;
            const Word figure = blank ? Word("-") : Word().fixed(force, 1000, 2);
            pen_.figure(x[side], base[side], figure.text, b36, "g", n24, force < 10 ? unsigned(faint) : unsigned(white),
                        anchor[side], force < 10 ? 0x46546a : unsigned(grey));
        }
    }

    static int abs_(int n) { return n < 0 ? -n : n; }

    Pen& pen_;
    const Centre& now_;
};
}
#endif
