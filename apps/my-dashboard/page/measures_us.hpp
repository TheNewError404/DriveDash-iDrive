// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// mph, lb-ft, horsepower of 550 ft-lb/s, degrees Fahrenheit and psi, from the metric values
#ifndef APPS_MY_DASHBOARD_PAGE_MEASURES_US_HPP
#define APPS_MY_DASHBOARD_PAGE_MEASURES_US_HPP
#include "apps/my-dashboard/page/numbers.hpp"

namespace dash {
// a value times a factor given in parts of a hundred thousand, rounded; high keeps it within an int
inline Value scaled(const Value& v, int factor, int high) {
    if (!v.valid) return v;
    return Value(int((int64_t(clamp(v.value, 0, high)) * factor + 50000) / 100000));
}

inline Value road_speed(const Value& kmh) { return scaled(kmh, 62137, 999); }
inline Value torque(const Value& nm) { return scaled(nm, 73756, 9999); }
inline Value power(const Value& ps) { return scaled(ps, 98632, 9999); }

inline int fahrenheit(int celsius) { return (celsius * 18 + (celsius < 0 ? -5 : 5)) / 10 + 32; }
inline Value temperature(const Value& celsius) {
    const Value v = within(celsius, -49, 159);
    return v.valid ? within(Value(fahrenheit(v.value)), -49, 999) : v;
}

// one decimal place, and nothing in front of a single digit
inline void boost_number(Models& m, unsigned model, unsigned base, const Value& mbar) {
    const Value tenths = scaled(mbar, 14504, 6800);
    fixed(m, model, base, 3, tenths);
    if (tenths.valid && tenths.value < 100) m.at(model + 2) = base + digit_blank;
}
inline void oil_pressure(Models& m, bool low, const Value& mbar) {
    tile(m, model_oil_pressure, low ? tone_hot : tone_white, scaled(mbar, 1450, 20000));
}

// a number in tens: the last two digits in one image, the others in the one beside it
inline void wide(Models& m, unsigned model, Tone color, const Value& number) {
    const Value v = within(number, 0, color == tone_hot ? 10 * hot_low + 9 : color == tone_warn ? 10 * warn_low + 9 :
                                      int(tens_white_high));
    const int first = color == tone_hot ? wide_hot : color == tone_warn ? wide_warn : 0;
    m.at(model) = img_wide + (!v.valid ? int(wide_minus) : v.value ? first + v.value % 10 : int(wide_zero));
    m.at(model + 1) = v.valid ? tens(color, v.value) : unsigned(img_tens_white);
}
inline void exhaust(Models& m, Tone color, const Value& celsius) {
    const Value c = within(celsius, 0, 2000);
    wide(m, model_exhaust, color, c.valid ? Value((fahrenheit(c.value) + 5) / 10) : c);
}
inline void rail(Models& m, Tone color, const Value& bar) { wide(m, model_rail, color, scaled(bar, 145038, 999)); }
inline Value rail_target(const Value& bar) { return scaled(bar, 29008, 999); }

inline void empty_wide(Models& m) { m.at(model_exhaust) = m.at(model_rail) = img_wide + wide_blank; }
}
#endif
