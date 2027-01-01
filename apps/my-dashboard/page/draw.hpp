// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// which image every model shows; the previews in the README follow the same rules
#ifndef APPS_MY_DASHBOARD_PAGE_DRAW_HPP
#define APPS_MY_DASHBOARD_PAGE_DRAW_HPP
#include "apps/my-dashboard/page/ignition.hpp"
#include "apps/my-dashboard/page/judge.hpp"

namespace dash {
// all that one panel needs; in the maximum view the values are the session's best
struct Shown {
    Readings values;
    Value throttle, brake;
    unsigned gear, status;
    bool maxima, blink, red, track;  // red: an alarm has begun
    Judged judged;            // in the maximum view only oil_low, for the session
    Shown() : gear(gear_none), status(status_waiting), maxima(false), blink(false), red(false), track(false) {}
};

// white, then the M colours, then red; cold oil marks the range to stay under, and from the shift point on all
// but the white part flashes
inline void rpm_bar(Models& m, const Shown& s) {
    const Value &rpm = s.values.rpm, &oil = s.values.oil;
    const int level = Models::level(rpm.valid ? rpm.value : 0, rpm_full, rpm_segments);
    const bool shift = !s.maxima && rpm.valid && rpm.value >= rpm_shift, dark = shift && s.blink;
    const bool cold = !s.maxima && !shift && oil.valid && oil.value < oil_warm_engine;
    const int mid = clamp(level - rpm_light, 0, rpm_red - rpm_light);
    m.at(model_rpm_bar) = img_rpm_low + clamp(level, 0, rpm_light);
    m.at(model_rpm_bar + 1) = dark ? unsigned(img_rpm_mid_dark) : (cold ? img_rpm_mid_cold : img_rpm_mid) + mid;
    m.at(model_rpm_bar + 2) = (dark ? img_rpm_high_dark : img_rpm_high) +
                              clamp(level - rpm_red, 0, rpm_segments - rpm_red);
}

inline void engine(Models& m, const Shown& s) {
    const Readings& v = s.values;
    rpm_bar(m, s);
    const bool red = v.rpm.valid && v.rpm.value >= rpm_shift;
    // in tens: nobody can read the last digit while it runs, and every change costs a redraw
    const Value rpm = v.rpm.valid ? Value((v.rpm.value + 5) / 10 * 10) : v.rpm;
    whole(m, model_rpm, red ? img_large_red : img_large, 4, rpm);
    whole(m, model_speed, img_large, 3, v.speed);
    m.at(model_gear) = img_gear + (s.maxima ? unsigned(gear_blank) : s.gear);
    tile(m, model_torque, tone_white, within(v.torque, 0, tens_white_high));
    tile(m, model_power, tone_white, within(v.power, 0, tens_white_high));
}

// the maximum view has the peak in the large digits, and nothing under them or on the arc
inline void boost(Models& m, const Shown& s) {
    const Readings& v = s.values;
    const bool target = v.boost_target.valid && !s.maxima;
    m.at(model_arc) = img_arc + Models::level(v.boost.valid ? v.boost.value : 0, boost_full_mbar, arc_segments);
    m.at(model_marker) = img_marker + (target ? Models::level(v.boost_target.value, boost_full_mbar, marker_steps)
                                              : unsigned(marker_steps + 1));
    fixed(m, model_boost, img_boost, 3, steps(v.boost, 10));
    if (s.maxima) blank(m, model_boost_target, img_target, 3);
    else fixed(m, model_boost_target, img_target, 3, steps(v.boost_target, 10));
    const Value open = steps(v.wastegate, 5);
    m.at(model_wastegate) = s.judged.flat_out && !s.maxima ? img_wastegate_shut + open.value
                                                           : small(img_wastegate, s.maxima, open, 0, wastegate_steps);
}

inline void tiles(Models& m, const Shown& s) {
    const Readings& v = s.values;
    pointed(m, model_oil_pressure, s.judged.oil_low, steps(v.oil_pressure, 100));
    tile(m, model_oil, tone(v.oil, oil_cold, oil_warn, oil_hot), within(v.oil, -49, 159));
    tile(m, model_coolant, tone(v.coolant, coolant_cold, coolant_warn, coolant_hot), within(v.coolant, -49, 159));
    tile(m, model_gearbox, tone(v.gearbox, gearbox_cold, gearbox_warn, gearbox_hot), within(v.gearbox, -49, 159));
    tile(m, model_iat, tone(v.iat, -100, iat_warn, iat_hot), within(v.iat, -49, 159));
    // the model's rare values from 1000 degrees up show as 999
    tile(m, model_exhaust, tone(v.exhaust, -100, exhaust_warn, exhaust_hot), within(v.exhaust, -49, 999));
    const Tone rail = s.judged.starved ? tone_hot : s.judged.rail_low ? tone_warn : tone_white;
    tile(m, model_rail, rail, within(v.rail, 0, 999));
    m.at(model_rail_target) = small(img_rail_target, s.maxima, steps(v.rail_target, 5), 0, rail_steps);
    pointed(m, model_afr, s.judged.lean, v.afr);
    m.at(model_afr_target) = small(img_afr, s.maxima, v.afr_target, afr_low, afr_high);
}

inline void pedals(Models& m, const Value& throttle, const Value& brake) {
    m.at(model_throttle) = img_throttle + Models::level(throttle.value, 100, throttle_segments);
    m.at(model_percent) = small(img_percent, false, throttle, 0, 100);
    m.at(model_brake) = img_brake + (brake.valid ? brake.value != 0 : 2);
}

// battery, slope and fuel quality, unless a banner covers them, the DME is silent or the maximum view is on; a count of
// superknocks takes the slope's place
inline void strip(Models& m, const Shown& s) {
    const bool banner = s.status >= status_alarm, silent = s.status == status_waiting || s.status == status_off;
    const bool hidden = banner || silent || s.maxima;
    m.at(model_volts) = small(img_volts, hidden, s.values.volts, volts_low, volts_high);
    m.at(model_ron) = small(img_ron, hidden, s.values.ron, ron_low, ron_high);
    slope(m, hidden || s.status >= status_knocked, s.values.slope);
    m.at(model_status) = img_status + s.status + (s.maxima && !banner ? status_alone : 0);
}

inline void draw(Models& m, const Shown& s) {
    const unsigned view = s.red ? 2 : s.maxima;
    m.at(model_back) = img_back + view;
    m.at(model_side_back) = img_side + view;
    engine(m, s);
    boost(m, s);
    tiles(m, s);
    pedals(m, s.throttle, s.brake);
    ignition(m, s.values, s.maxima);
    strip(m, s);
    // the maximum view has its title in that place
    m.at(model_track) = img_track + (!s.track || s.maxima ? track_none : s.red ? track_red : track_calm);
}

// the installed images: no digits at all rather than the minus of a missing value
inline void empty_panel(Models& m) {
    draw(m, Shown());
    m.at(model_gear) = img_gear + gear_blank;
    blank(m, model_rpm, img_large, 4);
    blank(m, model_speed, img_large, 3);
    blank(m, model_boost, img_boost, 3);
    blank(m, model_boost_target, img_target, 3);
    static const unsigned pairs[] = {model_torque, model_power, model_oil, model_oil_pressure, model_coolant,
                                     model_gearbox, model_iat, model_exhaust, model_rail, model_afr};
    for (unsigned i = 0; i < sizeof pairs / sizeof pairs[0]; ++i) blank(m, pairs[i], img_tile_white, 1);
    const Value none;
    m.at(model_afr_target) = small(img_afr, true, none, afr_low, afr_high);
    m.at(model_rail_target) = small(img_rail_target, true, none, 0, rail_steps);
    m.at(model_wastegate) = small(img_wastegate, true, none, 0, wastegate_steps);
    m.at(model_advance) = small(img_advance, true, none, -advance_low, advance_high);
    m.at(model_retard) = small(img_retard, true, none, 0, retard_steps);
    m.at(model_volts) = small(img_volts, true, none, volts_low, volts_high);
    m.at(model_ron) = small(img_ron, true, none, ron_low, ron_high);
}
}
#endif
