// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// image ids, model ids and gauge ranges; panel/ids.py reads these numbers, so both sides stay equal
#ifndef APPS_MY_DASHBOARD_PAGE_IDS_HPP
#define APPS_MY_DASHBOARD_PAGE_IDS_HPP

namespace dash {
// image ids; back and side come as live, maximum and red
enum {
    img_back = 55000, img_side = 55003,
    img_rpm_low = 55010, img_rpm_mid = 55040, img_rpm_mid_cold = 55050, img_rpm_mid_dark = 55060,
    img_rpm_high = 55070, img_rpm_high_dark = 55090,
    img_large = 55104, img_large_red = 55118, img_boost = 55132, img_target = 55146, img_gear = 55160,
    img_tile_white = 55180, img_tile_cold = 55192, img_tile_warn = 55204, img_tile_hot = 55216,
    img_tens_white = 55230, img_tens_cold = 55320, img_tens_warn = 55340, img_tens_hot = 55370,
    img_point_white = 55410, img_point_hot = 55441,
    img_arc = 55480, img_marker = 55520, img_wastegate = 55590, img_wastegate_shut = 55613,
    img_rail_target = 55620, img_afr = 55680,
    img_throttle = 55750, img_percent = 55780, img_brake = 55890,
    img_advance = 55900, img_fuel = 55963, img_bars = 55980, img_retard = 56030,
    img_volts = 56070, img_status = 56160, img_ron = 56200, img_slope = 56220, img_slope_sign = 56350,
    img_notice = 56400, img_stopwatch = 56410, img_track = 56520
};
// Chrono in page/template.xml: its state, the flag button's action there, its title, the image of the button to it,
// its three pictures from left to right with the notice over them, and the box that clears the best runs
enum {
    chrono_state = 50, chrono_best_action = 54, chrono_title = 56, chrono_icon = 53,
    chrono_picture = 62, chrono_notice = 65, chrono_clear_action = 58, chrono_clear_model = 59,
    notice_starting = 0, notice_off = 1, notice_none = 2, settings_state = 40, dash_state = 10, view_action = 22
};
// the dashboard's model ids, at most 60 on the page; the status comes last, as an alarm's banner covers what is there
enum {
    model_first = 200, model_back = 200, model_side_back = 201, model_rpm_bar = 202,
    model_rpm = 205, model_speed = 209, model_gear = 212, model_torque = 213, model_power = 215,
    model_arc = 217, model_marker = 218, model_boost = 219, model_boost_target = 222, model_wastegate = 225,
    model_oil = 226, model_oil_pressure = 228, model_coolant = 230, model_gearbox = 232,
    model_iat = 234, model_exhaust = 236, model_rail = 238, model_rail_target = 240, model_afr = 241,
    model_afr_target = 243,
    model_throttle = 244, model_percent = 245, model_brake = 246,
    model_advance = 247, model_bars = 248, model_retard = 251, model_volts = 252, model_ron = 253,
    model_slope = 254, model_slope_sign = 255, model_track = 256, model_status = 257, model_end = 258
};
// gauge ranges; the engine speed's bar is white below rpm_blue, then in the M colours, and red from rpm_red on
enum {
    rpm_segments = 45, rpm_light = 24, rpm_blue = 29, rpm_red = 33, rpm_full = 7500, rpm_shift = 5600,
    rpm_cold_line = 4500, arc_segments = 36, boost_full_mbar = 1500, marker_steps = 60, throttle_segments = 20
};
// all digits of a number but the last, as one image: each colour from 0 up to its low, then amber and red from their
// high on; white and cold go on with the minus alone and with the digits 1 to 4
enum { tens_minus = 85, tens_white_high = 849, tens_negatives = 5, cold_low = 7, warn_low = 15, warn_high = 85,
       hot_low = 29, hot_high = 95 };
// the same for a number with one decimal place, each image with the point, and then an empty one
enum { point_high = 29 };
// small numbers, each followed by an image for no value and an empty one: AFR and volts in tenths, advance in degrees,
// retard in halves of one, RON, rail target and wastegate in fives; two cylinders share an image, a degree a level
enum {
    afr_low = 100, afr_high = 160, advance_low = 15, advance_high = 45, retard_steps = 30, bar_levels = 6,
    ron_low = 91, ron_high = 98, rail_steps = 50, wastegate_steps = 20, volts_low = 80, volts_high = 160
};
// the slope's number: tenths of a percent below slope_whole of them, then whole ones up to slope_high, the image
// slope_last; its wedge with the sign: up and down, the same two for whole numbers, level, and nothing
enum { slope_whole = 100, slope_high = 35, slope_last = 125, slope_up = 0, slope_down = 1, slope_wide = 2,
       slope_level = 4, slope_none = 5 };
// the words of the track mode: nothing, as they are, and light on the red panel of an alarm
enum { track_none = 0, track_calm = 1, track_red = 2 };
// glyphs of the gear and of the status image
enum { gear_none = 0, gear_neutral = 1, gear_reverse = 2, gear_park = 3, gear_first = 4, gear_blank = 13,
       gear_glyphs = 14 };
// alarms by urgency, then the reminder; how long the panel turns red, and how long a name stays after its cause
enum { alarm_oil_pressure = 0, alarm_knock = 1, alarm_lean = 2, alarm_rail = 3, cold_engine = 4,
       alarm_kinds = 5, alarm_red_ms = 3000, alarm_hold_ms = 5000 };
// the status image: the DME reader's state, the counters read with no event, the superknocks seen, or an alarm; live
// and clear show the bottom row only; from status_alone on the ones before the alarms as texts, for the maxima
enum { status_waiting = 0, status_live = 1, status_off = 2, status_clear = 3, status_knocked = 4, knock_shown = 10,
       status_alarm = 14, status_alone = 19 };
// temperatures in degrees Celsius that change a number's colour
enum {
    oil_cold = 70, oil_warn = 125, oil_hot = 140, oil_warm_engine = 80,
    coolant_cold = 70, coolant_warn = 112, coolant_hot = 118,
    iat_warn = 50, iat_hot = 70, gearbox_cold = 50, gearbox_warn = 110, gearbox_hot = 120,
    exhaust_warn = 850, exhaust_hot = 950,
    oil_pressure_low_mbar = 1000, oil_pressure_rpm = 2000,
    // idle holds about 50 bar in the fuel rail: less with the engine running points at a fuel pump
    rail_low_bar = 40, running_rpm = 500,
    // full load: what counts for the highest retard and the leanest mixture; degrees that colour the retard
    load_pedal_pct = 70, load_rpm = 2000, retard_warn = 3, retard_hot = 6,
    // and what raises an alarm there: AFR in tenths over its target, rail pressure in percent under its own
    lean_margin = 10, rail_margin_pct = 20,
    // the turbo gives all it has: wastegate shut and still short of the boost target
    flat_out_rpm = 3000, wastegate_shut_pct = 10, boost_margin_mbar = 150,
    // a cold engine is driven too hard above rpm_cold_line or cold_nm, and with icy oil much earlier
    oil_icy = 50, icy_rpm = 3000, icy_nm = 250, cold_nm = 350
};
}
#endif
