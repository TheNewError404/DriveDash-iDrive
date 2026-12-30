// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// the values of this tick: the car's own data, and from the DME reader what the car does not give
#ifndef APPS_MY_DASHBOARD_PAGE_LIVE_HPP
#define APPS_MY_DASHBOARD_PAGE_LIVE_HPP
#include "apps/my-dashboard/page/dme.hpp"
#include "apps/my-dashboard/page/records.hpp"
#include "apps/my-dashboard/page/vitals.hpp"

namespace dash {
// a pressure above the ambient one, in mbar
inline Value gauge(const Value& absolute, const Value& ambient) {
    if (!absolute.valid || !ambient.valid) return Value();
    return Value(clamp(absolute.value - ambient.value, 0, 9999));
}

// petrol's air to fuel ratio in tenths, from lambda in thousandths; the sensor's all ones means no value
inline Value ratio(const Value& lambda) {
    const int none = 15999;
    if (!lambda.valid || lambda.value >= none) return Value();
    return Value(clamp((lambda.value * 147 + 500) / 1000, 0, 299));
}

// the tile has room for a petrol engine's rail; a diesel's goes to the drives only
inline Value petrol_rail(const Value& bar) { return bar.valid && bar.value <= 300 ? bar : Value(); }

inline Readings current(const Vitals& car, const Dme& dme) {
    Readings r;
    r.rpm = car.rpm();
    r.speed = car.speed();
    r.torque = within(car.torque(), 0, 999);
    // metric horsepower: torque times rpm over 7024
    if (r.rpm.valid && r.torque.valid) r.power = Value(clamp(r.torque.value * r.rpm.value / 7024, 0, 999));
    r.coolant = car.coolant();
    r.oil = car.oil();
    const Value air = dme.item(dme::ambient);
    r.boost = gauge(dme.item(dme::boost), air);
    r.oil_pressure = gauge(dme.item(dme::oil_pressure), air);
    r.iat = dme.item(dme::intake_air);
    r.gearbox = dme.item(dme::gearbox);
    r.exhaust = dme.item(dme::exhaust);
    r.rail = petrol_rail(dme.item(dme::rail));
    r.rail_target = petrol_rail(dme.item(dme::rail_target));
    r.wastegate = dme.item(dme::wastegate);
    r.boost_target = gauge(dme.item(dme::boost_target), air);
    r.afr = ratio(dme.item(dme::lambda));
    r.afr_target = ratio(dme.item(dme::lambda_target));
    r.volts = steps(dme.item(dme::battery), 100);
    r.slope = dme.item(dme::slope);
    r.advance = dme.item(dme::advance);
    for (int i = 0; i < Readings::cylinders; ++i) r.retard[i] = dme.item(dme::Item(dme::retard_1 + i));
    r.behind = dme.item(dme::behind);
    r.behind_who = clamp(dme.item(dme::behind_who).value, 0, Readings::cylinders - 1);
    // the DME's factor is 0 for RON 98 and 256 for RON 91
    const Value fuel = dme.item(dme::fuel);
    if (fuel.valid) r.ron = Value(ron_high - (fuel.value * (ron_high - ron_low) + 128) / 256);
    return r;
}
}
#endif
