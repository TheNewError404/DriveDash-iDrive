// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// the intervals that Chrono times and the units it writes; inside, speeds are km/h and ways are metres
#ifndef APPS_MY_DASHBOARD_CHRONO_UNITS_HPP
#define APPS_MY_DASHBOARD_CHRONO_UNITS_HPP

namespace chrono {
enum { none = -32768 };  // a value that is not known
enum { pulls = 5, spans = 10 };

struct Span {
    short from, to;  // in the unit that is written; a stop ends at 0
};

#ifdef DASH_US
static const char speed_unit[] = "mph", way_unit[] = "ft", book_title[] = "DriveDash Chrono 1 mph\n";
const float kmh_of_one = 1.609344f;
inline const Span& span(int i) {
    static const Span all[spans] = {{0, 60}, {0, 100}, {50, 70}, {60, 100}, {60, 130},
                                    {40, 0}, {60, 0}, {70, 0}, {80, 0}, {100, 0}};
    return all[i];
}
// what is written for km/h, for tenths of a metre and for metric horsepower
inline int speed_shown(int kmh) { return kmh == none ? kmh : int(kmh / kmh_of_one + 0.5f); }
inline int way_shown(int tenths) { return int(tenths * 3.28084f + (tenths < 0 ? -0.5f : 0.5f)); }
inline int power_shown(int ps) { return ps == none ? ps : int(ps * 0.98632f + 0.5f); }
#else
static const char speed_unit[] = "km/h", way_unit[] = "m", book_title[] = "DriveDash Chrono 1\n";
const float kmh_of_one = 1;
inline const Span& span(int i) {
    static const Span all[spans] = {{0, 100}, {0, 200}, {60, 100}, {80, 120}, {100, 200},
                                    {60, 0}, {80, 0}, {100, 0}, {130, 0}, {200, 0}};
    return all[i];
}
inline int speed_shown(int kmh) { return kmh; }
inline int way_shown(int tenths) { return tenths; }
inline int power_shown(int ps) { return ps; }
#endif

// the speeds of an interval in km/h
inline float from_kmh(int i) { return span(i).from * kmh_of_one; }
inline float to_kmh(int i) { return span(i).to * kmh_of_one; }
}
#endif
