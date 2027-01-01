# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# the strip under the boost: battery, slope and fuel quality, the superknocks counted, or an alarm's banner
import math

from ids import IDS
import icons
from ink import MINUS, Sheet, width_of
from numerals import SLOPE_WIDTH, VOLTS_WIDTH, reach
from theme import *

KNOCK = "Super knock "
# in the order of page/ids.hpp
ALARMS = ("OIL PRESSURE", "SUPER KNOCK", "LEAN MIXTURE", "FUEL PRESSURE")
TEXT_SIZE, COUNT_SIZE = 33, 30
NAME, UNIT_SIZE, BATTERY, WEDGE, GAP = UNDER_NAME, UNDER_UNIT, 42, 29, 34


# the three values, centred together under the boost: the battery symbol's left edge, the end of the volts, their unit,
# the wedge, the slope's percent sign, and the fuel quality's name and number
def row():
    volts = BATTERY + 10 + width_of("14.2", STRIP_SIZE, True)
    wedge = volts + 4 + width_of("V", UNIT_SIZE) + GAP
    percent = wedge + WEDGE + 7 + width_of("+0.0", STRIP_SIZE, True) + 3
    ron = percent + width_of("%", UNIT_SIZE) + GAP
    fuel = ron + width_of("RON", NAME, spacing=0.3) + 8
    end = fuel + width_of("98", STRIP_SIZE, True)
    return [MIDDLE - end / 2 + at for at in (0, volts, volts + 4, wedge, percent, ron, fuel)]


# the number of volts ends where its unit begins, so it is placed by its right edge
def volts_at():
    return round(row()[1]) + 1 - VOLTS_WIDTH


def slope_at():
    return round(row()[4] - 3) + 1 - SLOPE_WIDTH


def sign_at():
    return round(row()[3])


def ron_at():
    return round(row()[6]) - 1


# the wedge rises or falls to the right as the road does and carries the sign, which stands beside a number with a
# decimal or beside a whole one; in the order of page/ids.hpp
def signs():
    above, below = reach(STRIP_SIZE)
    tenths, whole = (WEDGE + 7 + width_of("+" + "0.0", STRIP_SIZE, True) - width_of(number, STRIP_SIZE, True)
                     for number in ("0.0", "00"))
    for right, sign in ((tenths, "+"), (tenths, MINUS), (whole, "+"), (whole, MINUS), (0, "0"), (0, "")):
        sheet = Sheet(math.ceil(whole) + 2, above + below)
        if sign == "0":
            sheet.rects(ICON, [(0, above - 3, WEDGE, 3)])
        elif sign:
            peak = 0 if sign == MINUS else WEDGE
            sheet.polygons(ICON, [[(0, above), (WEDGE, above), (peak, above - round(WEDGE * 0.62))]])
            sheet.text(right, above, sign, STRIP_SIZE, WHITE, "r", True)
        yield sheet.image


# centred with its lamp
def message(sheet, text, color, lamp):
    base = STATUS_BASE - STATUS_BOX[1]
    centre = MIDDLE - STATUS_BOX[0] + (8 if lamp else 0)
    wide = sheet.name(centre, base, text, TEXT_SIZE, color, "m")
    if lamp:
        sheet.disc(centre - wide / 2 - 11, base - 10, 4.5, lamp)


# a count of superknocks stands where the slope would be
def values(sheet, count=None):
    symbol, _, unit, _, percent, ron, _ = (at - STATUS_BOX[0] for at in row())
    base = STRIP_BASE - STATUS_BOX[1]
    high = round(BATTERY * icons.HEIGHT / icons.WIDTH)
    sheet.lay(ICON, icons.mask("battery", BATTERY), (round(symbol), base - 13 - high // 2))
    wide = sheet.text(unit, base, "V", UNIT_SIZE, UNIT)
    sheet.name(ron, base, "RON", NAME, INK)
    if count:
        sheet.name((unit + wide + ron) / 2, base, count, COUNT_SIZE, HOT, "m")
    else:
        sheet.text(percent, base, "%", UNIT_SIZE, UNIT)


# as large as the banner allows
def banner(sheet, text, fill, edge, ink):
    x, y, w, h = BANNER
    x, y = x - STATUS_BOX[0], y - STATUS_BOX[1]
    sheet.rounded(edge, (x, y, w, h), 9)
    if fill != edge:
        sheet.rounded(fill, (x + 2, y + 2, w - 4, h - 4), 7)
    size = 52
    while width_of(text, size, True) > w - 22:
        size -= 1
    sheet.text(x + w / 2, y + h / 2 + size * 0.36, text, size, ink, "m", True)


# the reader's state, a minus until the counters have been read, then the superknocks counted
def states():
    counts = [str(n) for n in range(1, IDS.knock_shown)] + [f"{IDS.knock_shown - 1}+"]
    return [("DME \u00b7\u00b7\u00b7", UNIT, None), (KNOCK + MINUS, INK, UNIT), ("DME Off", AMBER, AMBER),
            (KNOCK + "0", INK, GREEN), *((KNOCK + count, HOT, RED) for count in counts)]


# in the order of page/ids.hpp
def track():
    x, y, *size = TRACK_BOX
    for color in None, CALM, WHITE:
        sheet = Sheet(*size)
        if color:
            sheet.text(MIDDLE - x, TRACK_BASE - y, "Track mode", TRACK_SIZE, color, "m", True, 0.4)
        yield sheet.image


# the live view: no count without an event, and no values while the DME says nothing
def live(index, state):
    sheet = Sheet(*STATUS_BOX[2:])
    if index in (IDS.status_waiting, IDS.status_off):
        message(sheet, *state)
    else:
        values(sheet, state[0] if index >= IDS.status_knocked else None)
    return sheet.image


def images():
    size = STATUS_BOX[2:]
    for index, state in enumerate(states()):
        yield live(index, state)
    for text in ALARMS:
        sheet = Sheet(*size)
        banner(sheet, text, RED, RED, "#ffffff")
        yield sheet.image
    # calm, in the colour of the cold numbers
    sheet = Sheet(*size)
    banner(sheet, "COLD ENGINE", "#0c1622", COLD, COLD)
    yield sheet.image
    for state in states():
        sheet = Sheet(*size)
        message(sheet, *state)
        yield sheet.image
