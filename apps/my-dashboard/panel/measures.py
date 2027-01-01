# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# how the dashboard writes what is measured, as page/measures_metric.hpp and page/measures_us.hpp do it
from cells import HOT, MINUS, WARN, WHITE, clamp, fives, fixed, hundredths, pointed, tens, tile
from ids import IDS, US


def scaled(value, factor, high):
    return None if value is None else (clamp(value, 0, high) * factor + 50000) // 100000


def speed(kmh):
    return scaled(kmh, 62137, 999) if US else clamp(kmh, 0, 999)


def torque(nm):
    return clamp(scaled(nm, 73756, 9999) if US else nm, 0, IDS.tens_white_high)


def power(ps):
    return clamp(scaled(ps, 98632, 9999) if US else ps, 0, IDS.tens_white_high)


# rounded, a half away from zero
def fahrenheit(celsius):
    return (abs(celsius) * 18 + 5) // 10 * (-1 if celsius < 0 else 1) + 32


def temperature(celsius):
    value = clamp(celsius, -49, 159)
    return max(fahrenheit(value), -49) if US and value is not None else value


def boost(ids, model, base, mbar):
    if not US:
        return fixed(ids, model, base, 3, hundredths(mbar))
    tenths = scaled(mbar, 14504, 6800)
    fixed(ids, model, base, 3, tenths)
    if tenths is not None and tenths < 100:
        ids[model + 2] = base + MINUS + 1


def oil_pressure(ids, low, mbar):
    if US:
        tile(ids, IDS.model_oil_pressure, HOT if low else WHITE, scaled(mbar, 1450, 20000))
    else:
        pointed(ids, IDS.model_oil_pressure, low, None if mbar is None else (mbar + 50) // 100)


# a number in tens: the last two digits in one image, the others in the one beside it
def wide(ids, model, color, number):
    high, first = {WARN: (10 * IDS.warn_low + 9, IDS.wide_warn),
                   HOT: (10 * IDS.hot_low + 9, IDS.wide_hot)}.get(color, (IDS.tens_white_high, 0))
    value = clamp(number, 0, high)
    ids[model] = IDS.img_wide + (IDS.wide_minus if value is None else first + value % 10 if value else IDS.wide_zero)
    ids[model + 1] = IDS.img_tens_white if value is None else tens(color, value)


# the exhaust model can pass 999 degrees Celsius and is shown as 999
def exhaust(ids, color, celsius):
    if US:
        wide(ids, IDS.model_exhaust, color,
             None if celsius is None else (fahrenheit(clamp(celsius, 0, 2000)) + 5) // 10)
    else:
        tile(ids, IDS.model_exhaust, color, clamp(celsius, -49, 999))


def rail(ids, color, bar):
    if US:
        wide(ids, IDS.model_rail, color, scaled(bar, 145038, 999))
    else:
        tile(ids, IDS.model_rail, color, clamp(bar, 0, 999))


def rail_target(bar):
    return scaled(bar, 29008, 999) if US else fives(bar)
