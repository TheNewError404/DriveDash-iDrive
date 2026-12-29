// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// the image models of the dashboard and the helpers that put a value into their images
#ifndef APPS_MY_DASHBOARD_PAGE_NUMBERS_HPP
#define APPS_MY_DASHBOARD_PAGE_NUMBERS_HPP
#include "apps/my-dashboard/page/ids.hpp"
#include <stdint.h>
#include <stdlib.h>

namespace dash {
enum { digit_minus = 10, digit_blank = 11, digit_leading_one = 12, tile_digits = 12 };

// the image that each model of the dashboard shows
class Models {
public:
    enum { count = model_end - model_first };
    explicit Models(unsigned* images) : images_(images) {}
    unsigned& at(unsigned model) { return images_[model - model_first]; }

    // how many of all steps a bar shows for a value, rounded
    static unsigned level(int value, int full, int steps) {
        const int shown = value < 0 ? 0 : value > full ? full : value;
        return unsigned((2 * shown * steps + full) / (2 * full));
    }

private:
    unsigned* images_;
};

// a reading and whether there is one
struct Value {
    int value;
    bool valid;
    Value() : value(0), valid(false) {}
    explicit Value(int v) : value(v), valid(true) {}
};

inline int clamp(int value, int low, int high) {
    return value < low ? low : value > high ? high : value;
}

inline Value within(const Value& v, int low, int high) {
    return v.valid ? Value(clamp(v.value, low, high)) : v;
}

// rounded steps of a finer unit, for values from zero up
inline Value steps(const Value& v, int step) {
    return v.valid ? Value((v.value + step / 2) / step) : v;
}

// the engine's and the car's speed: leading cells stay blank and a missing value is a single minus
inline void whole(Models& m, unsigned model, unsigned base, unsigned cells, const Value& v) {
    int rest = abs(v.value);
    unsigned top = 0;
    for (unsigned i = 0; i < cells; ++i, rest /= 10) {
        const bool there = i ? v.valid && rest : true;
        if (there) top = i;
        m.at(model + i) = base + (!there ? int(digit_blank) : v.valid ? rest % 10 : int(digit_minus));
    }
    // the narrow 1 has an image that stands closer to the digit after it
    if (top && m.at(model + top) == base + 1) m.at(model + top) = base + digit_leading_one;
}

// value in units of the last place, so there is always a digit before the point; missing is all minus
inline void fixed(Models& m, unsigned model, unsigned base, unsigned cells, const Value& v) {
    int limit = 1;
    for (unsigned i = 0; i < cells; ++i) limit *= 10;
    int rest = v.valid ? clamp(v.value, 0, limit - 1) : 0;
    for (unsigned i = 0; i < cells; ++i, rest /= 10) m.at(model + i) = base + (v.valid ? rest % 10 : digit_minus);
}

inline void blank(Models& m, unsigned model, unsigned base, unsigned cells) {
    for (unsigned i = 0; i < cells; ++i) m.at(model + i) = base + digit_blank;
}

// the colours of the tiles' numbers, in the order of their images
enum Tone { tone_white, tone_cold, tone_warn, tone_hot };

inline Tone tone(const Value& t, int cold, int warn, int hot) {
    if (!t.valid) return tone_white;
    if (t.value >= hot) return tone_hot;
    if (t.value >= warn) return tone_warn;
    return t.value < cold ? tone_cold : tone_white;
}

// the image of all digits but the last; empty for a single digit
inline unsigned tens(Tone color, int value) {
    const int n = abs(value) / 10;
    if (color == tone_cold) return img_tens_cold + (value < 0 ? cold_low + 1 + n : n);
    if (color == tone_warn) return img_tens_warn + (n <= warn_low ? n : warn_low + 1 + n - warn_high);
    if (color == tone_hot) return img_tens_hot + (n <= hot_low ? n : hot_low + 1 + n - hot_high);
    return img_tens_white + (value < 0 ? tens_minus + n : n);
}

// a tile's number in two images: the last digit in its cell, the others in one beside it; missing is a minus
inline void tile(Models& m, unsigned model, Tone color, const Value& v) {
    m.at(model) = img_tile_white + tile_digits * color + (v.valid ? abs(v.value) % 10 : int(digit_minus));
    m.at(model + 1) = v.valid ? tens(color, v.value) : unsigned(img_tens_white);
}

// the same with one decimal place, from tenths
inline void pointed(Models& m, unsigned model, bool hot, const Value& tenths) {
    const Value v = within(tenths, 0, 10 * point_high + 9);
    m.at(model) = (hot ? img_tile_hot : img_tile_white) + (v.valid ? v.value % 10 : int(digit_minus));
    m.at(model + 1) = (hot ? img_point_hot : img_point_white) + (v.valid ? v.value / 10 : point_high + 1);
}

// one image for each whole value from low to high, then the one for no value and the empty one
inline unsigned small(unsigned base, bool empty, const Value& v, int low, int high) {
    if (empty) return base + high - low + 2;
    return base + (v.valid ? clamp(v.value, low, high) - low : high - low + 1);
}

// the slope from tenths of a percent, from ten percent on in whole ones: the wedge with its sign, and the number
inline void slope(Models& m, bool empty, const Value& v) {
    const int size = abs(v.value);
    const bool wide = size >= slope_whole;
    const Value whole(wide ? slope_whole + (size + 5 - slope_whole) / 10 : size);
    unsigned sign = (wide ? slope_wide : 0) + (v.value < 0 ? slope_down : slope_up);
    if (!size) sign = slope_level;
    if (empty || !v.valid) sign = slope_none;
    m.at(model_slope_sign) = img_slope_sign + sign;
    m.at(model_slope) = small(img_slope, empty, v.valid ? whole : v, 0, slope_last);
}
}
#endif
