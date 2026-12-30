// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// the sheet the road is drawn on: each shape is sampled six by six times per pixel, then spread in its colour
#ifndef APPS_MY_DASHBOARD_HUD_SHEET_HPP
#define APPS_MY_DASHBOARD_HUD_SHEET_HPP
#include <math.h>
#include <string.h>

namespace hud {
#include "build/my-dashboard/hud_tables.inc"

enum { wide = 250, high = 116, samples = 6 };
struct Point {
    float x, y;
};
struct Ink {
    unsigned char r, g, b;
};

class Sheet {
public:
    Sheet() : first_(high * samples), last_(-1), from_(wide * samples), to_(-1) {
        memset(samples_, 0, sizeof samples_);
        wipe();
    }

    void wipe() { memset(ink_, 0, sizeof ink_); }

    // a filled polygon; it stays empty where it overlaps itself
    void polygon(const Point* p, int n);

    // a line through several points, with round joints
    void polyline(const Point* p, int n, float width);

    static const Glyph* glyph(Font c, unsigned code);

    // the width of a text in pixels; a character that is not in the tables is skipped
    static float measure(const unsigned short* text, int n, Font c);

    void letters(const unsigned short* text, int n, float x, float base, Font c);

    // spreads the shapes drawn since the last time; edges nearly full or empty become sharp, for a smaller picture
    void spread(const Ink& t);

    // the pixel as the cluster wants it: five bits a colour, and nearly black is transparent
    unsigned short point(int x, int y) const {
        const float* c = ink_[y][x];
        return c[0] + c[1] + c[2] < 24 ? 0 : (unsigned short)(0x8000 | five(c[0]) << 10 | five(c[1]) << 5 | five(c[2]));
    }
    static unsigned five(float c) { return unsigned(c / 255 * 31 + 0.5f); }

private:
    enum { corners = 160, most_crossings = 32, words = (wide * samples + 31) / 32 };

    void spans(const int* x, const int* y, int n, int row, int bottom);

    void disc(const Point& p, float radius);

    void span(int row, int from, int a);

    int covered(int x, int y) const;

    unsigned samples_[high * samples][words + 1];
    float ink_[high][wide][3];
    int first_, last_, from_, to_;
};
}
#endif
