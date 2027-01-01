// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// what Chrono needs to know at every tick, and short texts without the C library's printf
#ifndef APPS_MY_DASHBOARD_CHRONO_SPANS_HPP
#define APPS_MY_DASHBOARD_CHRONO_SPANS_HPP
#include "apps/my-dashboard/chrono/units.hpp"
#include <string.h>

namespace chrono {
enum Mode { idle, pulling, braking };
// from a standstill the clock starts after one foot, as on a drag strip
const double rollout = 0.3048;

inline bool stops(int i) { return i >= pulls; }

inline int width(int i) {
    const Span& s = span(i);
    return s.from < s.to ? s.to - s.from : s.from - s.to;
}

// g in thousandths, positive while accelerating and to the right; slope in tenths of a percent, positive uphill
struct Moment {
    unsigned ms;
    int kmh, gas, brake, hp, along, across, slope;
    Moment() : ms(0), kmh(none), gas(none), brake(none), hp(none), along(none), across(none), slope(none) {}
};

// why a run may not become a record
enum Verdict { fine, short_lead, steep, no_slope };

template<unsigned room> struct Words {
    char text[room];

    Words() { memset(text, 0, sizeof text); }
    explicit Words(const char* first) {
        memset(text, 0, sizeof text);
        add(first);
    }

    bool empty() const { return !text[0]; }

    Words& add(const char* more) {
        unsigned n = strlen(text);
        while (*more && n + 1 < sizeof text) text[n++] = *more++;
        return *this;
    }

    Words& add(int number) { return fixed(number, 1, 0); }

    // a value in parts of a whole, rounded to so many places
    Words& fixed(int value, int parts, int places) {
        int scale = 1;
        for (int i = 0; i < places; ++i) scale *= 10;
        const unsigned size = value < 0 ? -value : value;
        unsigned rounded = (size * scale + parts / 2) / parts;
        if (value < 0 && rounded) add("-");
        char digits[14];
        unsigned at = sizeof digits - 1;
        digits[at] = 0;
        for (int i = 0; i <= places || rounded; ++i, rounded /= 10) {
            if (places && i == places) digits[--at] = '.';
            digits[--at] = char('0' + rounded % 10);
        }
        return add(digits + at);
    }
};
typedef Words<20> Word;

inline Word range(int i) { return Word().add(span(i).from).add("-").add(span(i).to); }
}
#endif
