// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// draws polygons, light and text on one part of the page, in the dashboard's colours
#ifndef APPS_MY_DASHBOARD_CHRONO_PEN_HPP
#define APPS_MY_DASHBOARD_CHRONO_PEN_HPP
#include "apps/my-dashboard/chrono/halo.hpp"

namespace chrono {
#ifdef DASH_US
#include <build/my-dashboard/letters-us.inc>
#else
#include <build/my-dashboard/letters.inc>
#endif

enum Colour {
    white = 0xffffff, grey = 0x93a1b2, night = 0x04070c, ink = 0xd8e0e9, blue = 0x1c69d4, light = 0x81c4ff,
    deep = 0x0c2f6b, rose = 0xff8a8f, red = 0xec2a37, deep_red = 0x5c0f18, amber = 0xffb340, green = 0x4ade80,
    unlit = 0x1c2838, road = 0x8fa3bf, faint = 0x55647a
};

// a pull is blue and a braking red: the bright end, the light around it and the dark end
struct Palette {
    unsigned bright, glow, dark;
};
inline Palette palette(bool brake) {
    const Palette both[] = {{light, blue, deep}, {rose, red, deep_red}};
    return both[brake ? 1 : 0];
}

enum { page_left = 1, page_right = 1033, page_middle = 517, wing_width = 336, wing_other = 700 };
enum Anchor { from_left, centred, from_right };

class Pen {
public:
    Pen(Canvas& onto, Stencil& stencil, Halo& halo) : canvas(onto), missing(0), stencil_(stencil), halo_(halo) {}

    Canvas& canvas;

    void polygon(const Point* p, int n, unsigned color, float strength = 1) {
        if (!stencil_.cut(p, n)) return;
        for (int j = 0; j < stencil_.height; ++j) {
            float sum = 0;
            for (int i = 0; i < stencil_.width; ++i)
                canvas.dot(stencil_.left + i, stencil_.top + j, color, stencil_.next(sum, i, j) * strength);
        }
    }

    // a leaning rectangle, and a piece of a ring between two angles in degrees
    void bar(float x, float y, float w, float h, float tilt, unsigned color) {
        const Point p[] = {{x + tilt, y}, {x + w + tilt, y}, {x + w, y + h}, {x, y + h}};
        polygon(p, 4, color);
    }
    static int sector(Point* p, float x, float y, float inner, float outer, float start, float end) {
        enum { cuts = 4 };
        for (int i = 0; i <= cuts; ++i) {
            float across, down;
            sine((start + (end - start) * i / cuts) * 0.017453293f, across, down);
            p[i].x = x + outer * across;
            p[i].y = y + outer * down;
            p[2 * cuts + 1 - i].x = x + inner * across;
            p[2 * cuts + 1 - i].y = y + inner * down;
        }
        return 2 * cuts + 2;
    }

    // light: shapes first, then their glow over the canvas
    void shine(int step) { halo_.begin(canvas, step); }
    void lit(const Point* p, int n) { halo_.add(stencil_, p, n); }
    void lit(float x, float y, float w, float h) { halo_.box(stencil_, x, y, w, h); }
    void glow(unsigned color, float radius, float strength) {
        halo_.blur(radius);
        halo_.lay(canvas, color, strength);
    }

    static float wide(Font font, const char* text) {
        float sum = 0;
        for (; *text; ++text) sum += advance(font, *text) + (text[1] ? spacing() : 0);
        return sum;
    }
    // digits all take the same room
    static float number_wide(Font font, const char* text) {
        float sum = 0;
        for (; *text; ++text) sum += room(font, *text);
        return sum;
    }

    float text(float x, float base, const char* text, Font font, unsigned color, Anchor anchor = from_left) {
        const float whole = wide(font, text);
        float at = x - (anchor == from_left ? 0 : anchor == centred ? whole / 2 : whole);
        for (; *text; ++text) {
            letter(at, base, font, *text, color);
            at += advance(font, *text) + spacing();
        }
        return whole;
    }
    void number(float right, float base, const char* text, Font font, unsigned color) {
        float at = right - number_wide(font, text);
        for (; *text; ++text) {
            const float cell = room(font, *text);
            letter(at + (cell - advance(font, *text)) / 2, base, font, *text, color);
            at += cell;
        }
    }
    // a number with its unit, placed together
    void figure(float x, float base, const char* value, Font font, const char* unit, Font small, unsigned color,
                Anchor anchor = from_left, unsigned quiet = grey) {
        const float digits = number_wide(font, value), whole = digits + (*unit ? 6 + wide(small, unit) : 0);
        const float right = x - (anchor == from_left ? 0 : anchor == centred ? whole / 2 : whole) + digits;
        number(right, base, value, font, color);
        text(right + 6, base, unit, small, quiet);
    }

    int missing;  // characters that a font does not have

private:
    static float spacing() { return 0.3f; }

    static const Letter* find(Font font, char code) {
        const Letters& f = fonts[font];
        for (int i = 0; i < f.count; ++i)
            if (letters[f.first + i].code == code) return &letters[f.first + i];
        return 0;
    }
    static float advance(Font font, char code) {
        const Letter* l = find(font, code);
        return l ? l->advance / 64.0f : 0;
    }
    static float room(Font font, char code) {
        return code >= '0' && code <= '9' ? float(fonts[font].pitch) : advance(font, code);
    }

    void letter(float x, float base, Font font, char code, unsigned color) {
        const Letter* l = find(font, code);
        if (!l) {
            ++missing;
            return;
        }
        const int left = below(x + 0.5f) + l->left, top = below(base + 0.5f) + l->top;
        for (int i = 0; i < l->wide * l->high; ++i) {
            const unsigned both = letter_bits[l->at + i / 2], step = i & 1 ? both >> 4 : both & 15;
            if (step) canvas.dot(left + i % l->wide, top + i / l->wide, color, step / 15.0f);
        }
    }

    Stencil& stencil_;
    Halo& halo_;
};
}
#endif
