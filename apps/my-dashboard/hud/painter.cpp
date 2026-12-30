// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// the bar, the gear and the road in one picture, and its compression
#include "painter.hpp"

namespace hud {
int Painter::paint(int step, char gear, const Step* road, unsigned char* out, bool night) {
    const bool red = step >= shift_step;
    bar(step < 0 ? 0 : step > last_step ? last_step : step);
    gear_glyph(gear, red);
    if (!road) {
        has_road_ = false;
        for (int i = 0; i < wide * high; ++i) whole_[i] = below_[i];
        if (night) evening();
        return compress(whole_, out);
    }
    const bool fresh = !has_road_ || memcmp(&last_, road, sizeof last_);
    if (fresh) variant_ = 0;
    // when too big: first without the dashes, then with a shorter road name, and in the end with the arrow alone
    for (bool again = fresh;; again = true) {
        if (again) spread_road(*road);
        for (int i = 0; i < wide * high; ++i) whole_[i] = brighter(below_[i], road_[i]);
        if (night) evening();
        const int n = compress(whole_, out);
        if (n <= most_bytes + 4 || variant_ == 3) return n;
        ++variant_;
    }
}

void Painter::bar(int step) {
    const int from = step >= shift_step ? shift_step : 0;
    memset(below_, 0, sizeof below_);
    for (int i = bar_first[from]; i < bar_first[step + 1]; ++i) below_[bar_places[i]] = bar_inks[i];
}

void Painter::gear_glyph(char gear, bool red) {
    const char* mark = gear ? strchr(gear_signs, gear) : 0;
    const unsigned char* m = gears + (mark ? mark - gear_signs : 0) * gear_side * gear_side;
    const float ink[] = {red ? 235.0f : 244.0f, red ? 36.0f : 246.0f, red ? 40.0f : 248.0f};
    for (int i = 0; i < gear_side * gear_side; ++i) {
        if (!m[i]) continue;
        const float part = m[i] / 255.0f, r = ink[0] * part, g = ink[1] * part, b = ink[2] * part;
        unsigned short& p = below_[(gear_top + i / gear_side) * wide + gear_left + i % gear_side];
        if (r + g + b >= 24)
            p = brighter(p, (unsigned short)(0x8000 | Sheet::five(r) << 10 | Sheet::five(g) << 5 | Sheet::five(b)));
    }
}

void Painter::spread_road(const Step& p) {
    guide_.draw(p, variant_ < 3, variant_ == 0 || variant_ == 2, variant_ >= 2);
    for (int i = 0; i < wide * high; ++i) road_[i] = sheet_.point(i % wide, i / wide);
    memcpy(&last_, &p, sizeof last_);
    has_road_ = true;
}

void Painter::evening() {
    enum { letter_width = 14, signs_from = 98 };
    for (int y = 0; y < high; ++y) {
        unsigned short* row = whole_ + y * wide;
        for (int x = 0; x < wide;) {
            int end = x;
            while (end < wide && grey(row[end])) ++end;
            const bool inside = y >= signs_from && x && end < wide && end - x <= letter_width &&
                                sign(row[x - 1]) && sign(row[end]);
            for (int i = x; i < end && !inside; ++i) {
                const unsigned light = row[i] >> 10 & 31;
                row[i] = (unsigned short)(0x8000 | light << 10 | (light * 17 + 15) / 31 << 5 | (light * 4 + 15) / 31);
            }
            x = end > x ? end : x + 1;
        }
    }
}

int Painter::compress(const unsigned short* p, unsigned char* out) {
    enum { row_step = 252, all = row_step * high };
    static const unsigned char head[] = {0, wide, 0, high};
    memcpy(out, head, 4);
    unsigned char* o = out + 4;
    Reader l(p);
    for (int i = 0; i < all;) {
        int n = 1;
        const unsigned v = l.at(i);
        while (i + n < all && l.at(i + n) == v) ++n;
        if (n > 1) {
            int rest = n;
            for (; rest > 1; rest -= rest < 128 ? rest : 128) {
                *o++ = (unsigned char)(0x80 | ((rest < 128 ? rest : 128) - 1));
                *o++ = (unsigned char)v;
                *o++ = (unsigned char)(v >> 8);
            }
            i += n - rest;
            if (!rest) continue;
        }
        // loose pixels: up to the next two equal ones
        unsigned char* covered = o++;
        int loose = 0;
        while (i < all && loose < 128 && (!loose || i + 1 >= all || l.at(i) != l.at(i + 1))) {
            *o++ = (unsigned char)l.at(i);
            *o++ = (unsigned char)(l.at(i++) >> 8);
            ++loose;
        }
        *covered = (unsigned char)(loose - 1);
    }
    while ((o - out) & 3) *o++ = 0;
    for (unsigned char* q = out + 4; q < o; q += 4) {
        const unsigned char a = q[0], b = q[1];
        q[0] = q[3];
        q[1] = q[2];
        q[2] = b;
        q[3] = a;
    }
    return int(o - out);
}
}
