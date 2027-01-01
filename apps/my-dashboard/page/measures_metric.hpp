// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// km/h, Nm, degrees Celsius and bar, as the car gives them
#ifndef APPS_MY_DASHBOARD_PAGE_MEASURES_METRIC_HPP
#define APPS_MY_DASHBOARD_PAGE_MEASURES_METRIC_HPP
#include "apps/my-dashboard/page/numbers.hpp"

namespace dash {
inline const Value& road_speed(const Value& kmh) { return kmh; }
inline const Value& torque(const Value& nm) { return nm; }
inline const Value& power(const Value& ps) { return ps; }
inline Value temperature(const Value& celsius) { return within(celsius, -49, 159); }

// two decimal places, from thousandths of a bar
inline void boost_number(Models& m, unsigned model, unsigned base, const Value& mbar) {
    fixed(m, model, base, 3, steps(mbar, 10));
}
inline void oil_pressure(Models& m, bool low, const Value& mbar) {
    pointed(m, model_oil_pressure, low, steps(mbar, 100));
}
// the model's rare values from 1000 degrees up show as 999
inline void exhaust(Models& m, Tone color, const Value& celsius) {
    tile(m, model_exhaust, color, within(celsius, -49, 999));
}
inline void rail(Models& m, Tone color, const Value& bar) { tile(m, model_rail, color, within(bar, 0, 999)); }
inline Value rail_target(const Value& bar) { return steps(bar, 5); }
// every pair of images starts the same here
inline void empty_wide(Models&) {}
}
#endif
