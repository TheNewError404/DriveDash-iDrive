# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# how a value becomes the images of its cells, as page/numbers.hpp does it
from ids import IDS

MINUS, BLANK, LEADING_ONE = 10, 11, 12
WHITE, COLD, WARN, HOT = range(4)


def level(value, limit, count):
    if value <= 0:
        return 0
    return count if value >= limit else (value * count + limit // 2) // limit


def clamp(value, low, high):
    return None if value is None else min(max(value, low), high)


def hundredths(mbar):
    return None if mbar is None else (clamp(mbar, 0, 9999) + 5) // 10


def whole(ids, model, base, cells, value):
    sign = value is not None and value < 0
    digits = 0 if value is None else abs(value)
    count = min(len(str(digits)) + sign, cells)
    for i in range(cells):
        glyph = BLANK
        if i < count:
            glyph = MINUS if value is None or (sign and i + 1 == count) else digits % 10
            digits //= 10
        ids[model + i] = base + glyph
    if count > 1 and ids[model + count - 1] == base + 1:
        ids[model + count - 1] = base + LEADING_ONE


def fixed(ids, model, base, cells, value):
    rest = clamp(value or 0, 0, 10 ** cells - 1)
    for i in range(cells):
        ids[model + i] = base + (MINUS if value is None else rest % 10)
        rest //= 10


def blank(ids, model, base, cells):
    for i in range(cells):
        ids[model + i] = base + BLANK


def tone(value, cold, warn, hot):
    if value is None:
        return WHITE
    return HOT if value >= hot else WARN if value >= warn else COLD if value < cold else WHITE


# the image of all digits but the last
def tens(color, value):
    n = abs(value) // 10
    if color == COLD:
        return IDS.img_tens_cold + (IDS.cold_low + 1 + n if value < 0 else n)
    if color == WARN:
        return IDS.img_tens_warn + (n if n <= IDS.warn_low else IDS.warn_low + 1 + n - IDS.warn_high)
    if color == HOT:
        return IDS.img_tens_hot + (n if n <= IDS.hot_low else IDS.hot_low + 1 + n - IDS.hot_high)
    return IDS.img_tens_white + (IDS.tens_minus + n if value < 0 else n)


def tile(ids, model, color, value):
    ids[model] = IDS.img_tile_white + 12 * color + (MINUS if value is None else abs(value) % 10)
    ids[model + 1] = IDS.img_tens_white if value is None else tens(color, value)


# a tile's number with one decimal place, from tenths
def pointed(ids, model, hot, value):
    value = clamp(value, 0, 10 * IDS.point_high + 9)
    ids[model] = (IDS.img_tile_hot if hot else IDS.img_tile_white) + (MINUS if value is None else value % 10)
    ids[model + 1] = (IDS.img_point_hot if hot else IDS.img_point_white) + (
        IDS.point_high + 1 if value is None else value // 10)


# one image for each whole value from low to high, then the one for no value and the empty one
def small(base, empty, value, low, high):
    if empty:
        return base + high - low + 2
    return base + (high - low + 1 if value is None else clamp(value, low, high) - low)


# the slope from tenths of a percent: the wedge with its sign, and the number
def slope(ids, empty, value):
    size = abs(value or 0)
    wide = size >= IDS.slope_whole
    shown = min(IDS.slope_whole + (size + 5) // 10 - IDS.slope_whole // 10, IDS.slope_last) if wide else size
    none = empty or value is None
    ids[IDS.model_slope_sign] = IDS.img_slope_sign + (
        IDS.slope_none if none else IDS.slope_level if not value else
        (IDS.slope_wide if wide else 0) + (IDS.slope_down if value < 0 else IDS.slope_up))
    ids[IDS.model_slope] = small(IDS.img_slope, empty, None if value is None else shown, 0, IDS.slope_last)


# bar or percent in steps of five, and tenths of a degree in steps of half a degree
def fives(value):
    return None if value is None else (value + 2) // 5
