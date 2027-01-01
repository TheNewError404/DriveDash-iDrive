# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# the image each model shows for a set of values, as page/draw.hpp chooses it; for the preview and the test
from cells import (HOT, WARN, WHITE, blank, clamp, fives, fixed, hundredths, level, pointed, slope, small, tile,
                   tone, whole)
from ids import IDS


# white, then the M colours, then red; cold oil marks the range to stay under, and the shift point makes it flash
def rpm_bar(ids, v):
    rpm, oil, maxima = v.get("rpm"), v.get("oil"), v.get("maxima")
    lit = level(rpm or 0, IDS.rpm_full, IDS.rpm_segments)
    shift = not maxima and rpm is not None and rpm >= IDS.rpm_shift
    dark = shift and v.get("blink")
    cold = not maxima and not shift and oil is not None and oil < IDS.oil_warm_engine
    mid = clamp(lit - IDS.rpm_light, 0, IDS.rpm_red - IDS.rpm_light)
    high = clamp(lit - IDS.rpm_red, 0, IDS.rpm_segments - IDS.rpm_red)
    ids[IDS.model_rpm_bar] = IDS.img_rpm_low + clamp(lit, 0, IDS.rpm_light)
    ids[IDS.model_rpm_bar + 1] = (IDS.img_rpm_mid_dark if dark else
                                  (IDS.img_rpm_mid_cold if cold else IDS.img_rpm_mid) + mid)
    ids[IDS.model_rpm_bar + 2] = (IDS.img_rpm_high_dark if dark else IDS.img_rpm_high) + high


def engine(ids, v):
    rpm, torque, maxima = v.get("rpm"), clamp(v.get("torque"), 0, 999), v.get("maxima")
    rpm_bar(ids, v)
    red = rpm is not None and rpm >= IDS.rpm_shift
    whole(ids, IDS.model_rpm, IDS.img_large_red if red else IDS.img_large, 4,
          None if rpm is None else (rpm + 5) // 10 * 10)
    whole(ids, IDS.model_speed, IDS.img_large, 3, clamp(v.get("speed"), 0, 999))
    ids[IDS.model_gear] = IDS.img_gear + (IDS.gear_blank if maxima else v.get("gear") or IDS.gear_none)
    # the page computes power from torque and rpm; the session maximum is kept by itself, so a picture can give it
    power = v.get("power")
    if power is None and torque is not None and rpm is not None:
        power = torque * rpm // 7024
    tile(ids, IDS.model_torque, WHITE, clamp(torque, 0, IDS.tens_white_high))
    tile(ids, IDS.model_power, WHITE, clamp(power, 0, IDS.tens_white_high))


def boost(ids, v):
    value, target, maxima = v.get("boost"), v.get("boost_target"), v.get("maxima")
    is_open = fives(v.get("wastegate"))
    ids[IDS.model_arc] = IDS.img_arc + level(value or 0, IDS.boost_full_mbar, IDS.arc_segments)
    fixed(ids, IDS.model_boost, IDS.img_boost, 3, hundredths(value))
    ids[IDS.model_marker] = IDS.img_marker + (IDS.marker_steps + 1 if maxima or target is None else
                                              level(target, IDS.boost_full_mbar, IDS.marker_steps))
    if maxima:
        blank(ids, IDS.model_boost_target, IDS.img_target, 3)
    else:
        fixed(ids, IDS.model_boost_target, IDS.img_target, 3, hundredths(target))
    ids[IDS.model_wastegate] = (IDS.img_wastegate_shut + is_open if v.get("flat_out") and not maxima else
                                small(IDS.img_wastegate, maxima, is_open, 0, IDS.wastegate_steps))


# what page/judge.hpp says about the live values; the maximum view has oil_low alone, for the session
def judged(v, name):
    return not v.get("maxima") and v.get(name, False)


def tiles(ids, v):
    p, maxima = v.get("oil_pressure"), v.get("maxima")
    pointed(ids, IDS.model_oil_pressure, v.get("oil_low", False), None if p is None else (p + 50) // 100)
    for model, key, cold, warn, hot in (
            (IDS.model_oil, "oil", IDS.oil_cold, IDS.oil_warn, IDS.oil_hot),
            (IDS.model_coolant, "coolant", IDS.coolant_cold, IDS.coolant_warn, IDS.coolant_hot),
            (IDS.model_gearbox, "gearbox", IDS.gearbox_cold, IDS.gearbox_warn, IDS.gearbox_hot),
            (IDS.model_iat, "iat", -100, IDS.iat_warn, IDS.iat_hot),
            (IDS.model_exhaust, "exhaust", -100, IDS.exhaust_warn, IDS.exhaust_hot)):
        value = v.get(key)
        # the exhaust model can pass 999 degrees and is shown as 999
        tile(ids, model, tone(value, cold, warn, hot), clamp(value, -49, 999 if key == "exhaust" else 159))
    color = HOT if judged(v, "starved") else WARN if judged(v, "rail_low") else WHITE
    tile(ids, IDS.model_rail, color, clamp(v.get("rail"), 0, 999))
    ids[IDS.model_rail_target] = small(IDS.img_rail_target, maxima, fives(v.get("rail_target")), 0, IDS.rail_steps)
    pointed(ids, IDS.model_afr, judged(v, "lean"), v.get("afr"))
    ids[IDS.model_afr_target] = small(IDS.img_afr, maxima, v.get("afr_target"), IDS.afr_low, IDS.afr_high)


# angles in tenths of a degree, the retard by cylinder; the maximum view has the fuel instead of the advance
def ignition(ids, v):
    advance, retard = v.get("advance"), v.get("retard")
    shown = None if advance is None else (advance + 1005) // 10 - 100
    ids[IDS.model_advance] = (small(IDS.img_fuel, False, v.get("ron"), IDS.ron_low, IDS.ron_high)
                              if v.get("maxima") else
                              small(IDS.img_advance, False, shown, -IDS.advance_low, IDS.advance_high))
    levels = [clamp((angle + 5) // 10, 0, IDS.bar_levels) for angle in retard or [0] * 6]
    for i in range(3):
        ids[IDS.model_bars + i] = IDS.img_bars + levels[2 * i] * (IDS.bar_levels + 1) + levels[2 * i + 1]
    ids[IDS.model_retard] = small(IDS.img_retard, False, fives(max(retard) if retard else None), 0, IDS.retard_steps)


# alarm: the kind that page/ids.hpp numbers; knock: the superknocks counted, left out while the counters have not been
# read; dme: the reader's state
def status(v):
    knock, state = v.get("knock"), v.get("dme", IDS.status_live)
    if v.get("alarm") is not None:
        return IDS.status_alarm + v["alarm"]
    if knock:
        return IDS.status_knocked + min(knock, IDS.knock_shown) - 1
    if state == IDS.status_live and knock == 0:
        return IDS.status_clear
    return state


# battery, slope and fuel quality, unless a banner covers them, the DME is silent or the maximum view is on; a count
# of superknocks takes the slope's place
def strip(ids, v):
    shown, maxima = status(v), bool(v.get("maxima"))
    banner, silent = shown >= IDS.status_alarm, shown in (IDS.status_waiting, IDS.status_off)
    hidden = banner or silent or maxima
    ids[IDS.model_volts] = small(IDS.img_volts, hidden, v.get("volts"), IDS.volts_low, IDS.volts_high)
    ids[IDS.model_ron] = small(IDS.img_ron, hidden, v.get("ron"), IDS.ron_low, IDS.ron_high)
    slope(ids, hidden or shown >= IDS.status_knocked, v.get("slope"))
    ids[IDS.model_status] = IDS.img_status + shown + (IDS.status_alone if maxima and not banner else 0)


def pedals(ids, v):
    throttle, brake = v.get("throttle"), v.get("brake")
    ids[IDS.model_throttle] = IDS.img_throttle + level(throttle or 0, 100, IDS.throttle_segments)
    ids[IDS.model_percent] = small(IDS.img_percent, False, throttle, 0, 100)
    ids[IDS.model_brake] = IDS.img_brake + (2 if brake is None else bool(brake))


# every model's image for values in the page's units, missing ones left out; the maximum view gets the session's best
def choose(v):
    view = 2 if v.get("red") else bool(v.get("maxima"))
    ids = {IDS.model_back: IDS.img_back + view, IDS.model_side_back: IDS.img_side + view}
    for part in (engine, boost, tiles, pedals, ignition):
        part(ids, v)
    strip(ids, v)
    shown = v.get("track") and not v.get("maxima")
    ids[IDS.model_track] = IDS.img_track + (0 if not shown else IDS.track_red if v.get("red") else IDS.track_calm)
    return ids


# what the installed description shows: no digits rather than the minus of a missing value
def empty():
    ids = choose({"dme": IDS.status_waiting})
    for model, base, count in (
            (IDS.model_rpm, IDS.img_large, 4), (IDS.model_speed, IDS.img_large, 3),
            (IDS.model_boost, IDS.img_boost, 3), (IDS.model_boost_target, IDS.img_target, 3),
            *((model, IDS.img_tile_white, 1) for model in (
                IDS.model_torque, IDS.model_power, IDS.model_oil, IDS.model_oil_pressure, IDS.model_coolant,
                IDS.model_gearbox, IDS.model_iat, IDS.model_exhaust, IDS.model_rail, IDS.model_afr))):
        blank(ids, model, base, count)
    for model, base, low, high in (
            (IDS.model_afr_target, IDS.img_afr, IDS.afr_low, IDS.afr_high),
            (IDS.model_rail_target, IDS.img_rail_target, 0, IDS.rail_steps),
            (IDS.model_wastegate, IDS.img_wastegate, 0, IDS.wastegate_steps),
            (IDS.model_advance, IDS.img_advance, -IDS.advance_low, IDS.advance_high),
            (IDS.model_retard, IDS.img_retard, 0, IDS.retard_steps),
            (IDS.model_volts, IDS.img_volts, IDS.volts_low, IDS.volts_high),
            (IDS.model_ron, IDS.img_ron, IDS.ron_low, IDS.ron_high)):
        ids[model] = small(base, True, None, low, high)
    slope(ids, True, None)
    ids[IDS.model_gear] = IDS.img_gear + IDS.gear_blank
    return ids
