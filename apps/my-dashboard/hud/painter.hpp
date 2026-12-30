// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// the whole picture, the wide bar with gear and directions, compressed as the cluster wants it
#ifndef APPS_MY_DASHBOARD_HUD_PAINTER_HPP
#define APPS_MY_DASHBOARD_HUD_PAINTER_HPP
#include "road.hpp"
#include <stdlib.h>

namespace hud {
class Painter {
public:
    enum { room = 4 + 2 * wide * high + 1024 };

    Painter() : guide_(sheet_), has_road_(false), variant_(0) {}

    // step: 0 to 160, one for each 50 rpm; gear: '-' when unknown; road null: the bar alone
    // returns the bytes ready to send, the size included
    int paint(int step, char gear, const Step* road, unsigned char* out, bool night = false);

private:
    void bar(int step);

    void gear_glyph(char gear, bool red);

    void spread_road(const Step& p);

    static bool grey(unsigned p) {
        const int r = p >> 10 & 31, g = p >> 5 & 31, b = p & 31;
        return p && abs(r - g) <= 4 && abs(g - b) <= 4 && abs(r - b) <= 4;
    }
    // the ground of a sign: more blue or more green than red
    static bool sign(unsigned p) {
        const unsigned red = p >> 10 & 31;
        return p && !grey(p) && ((p & 31) > red || (p >> 5 & 31) > red);
    }

    // in the evening the cluster writes the speed in orange: white and grey follow, red and the signs stay as they are
    void evening();

    static unsigned short brighter(unsigned a, unsigned b) {
        if (!a || !b) return (unsigned short)(a | b);
        unsigned p = 0x8000;
        for (int s = 0; s < 15; s += 5) p |= (a >> s & 31) > (b >> s & 31) ? a & 31u << s : b & 31u << s;
        return (unsigned short)p;
    }

    // runs of equal and of different pixels, 16 bits each; a row grows to 252 pixels, and bytes turn in groups of four
    static int compress(const unsigned short* p, unsigned char* out);

    // pixel number i in the cluster's order: swapped in pairs, with the bytes turned
    struct Reader {
        const unsigned short* p;
        explicit Reader(const unsigned short* q) : p(q) {}
        unsigned at(int i) const {
            i ^= 1;
            const int x = i % 252, y = i / 252;
            const unsigned v = p[y * wide + (x < wide ? x : wide - 1)];
            return (v >> 8 | v << 8) & 0xffff;
        }
    };

    Sheet sheet_;
    Road guide_;
    bool has_road_;
    int variant_;
    Step last_;
    unsigned short below_[wide * high], road_[wide * high], whole_[wide * high];
};
}
#endif
