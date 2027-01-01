# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# the images of the numbers: single digits, all digits but the last, and small numbers that are one image each
import math

from ids import IDS, US
from ink import MINUS, Sheet, pitch, width_of
from gauges import severity
from theme import *


# how far a digit reaches above the baseline and below it
def reach(size):
    return math.ceil(size * 0.74) + 1, 2


# a text that ends or begins at an edge of its image, or stands in its middle
def written(text, size, width, color, anchor="m", shift=0):
    above, below = reach(size)
    sheet = Sheet(width, above + below)
    sheet.text({"l": 1, "m": width / 2, "r": width - 1}[anchor] + shift, above, text, size, color, anchor, True)
    return sheet.image


def digits(size, color):
    return (written(char, size, pitch(size) + 2, color) for char in ("0123456789" + MINUS + " "))


# for the last cell of a number: its narrow 1 stands a little closer to the digit before it
def last_digits(size, color):
    for index, image in enumerate(digits(size, color)):
        yield written("1", size, pitch(size) + 2, color, shift=-2) if index == 1 else image


# and a 1 for the front of a number, as close to the next digit as the font sets it
def leading_digits(size, color):
    yield from digits(size, color)
    yield written("1", size, pitch(size) + 2, color, "r")


# every digit of a tile's number but the last: each colour only where its values lie
def tens(color):
    upper = {WHITE: range(IDS.tens_minus), COLD: range(IDS.cold_low + 1),
             AMBER: [*range(IDS.warn_low + 1), *range(IDS.warn_high, IDS.hot_high)],
             HOT: [*range(IDS.hot_low + 1), *range(IDS.hot_high, 100)]}[color]
    texts = [str(n) if n else "" for n in upper]
    if color in (WHITE, COLD):
        texts += [MINUS + (str(n) if n else "") for n in range(IDS.tens_negatives)]
    return (written(text, MEDIUM, tens_width(), color, "r") for text in texts)


def tens_width():
    return 2 * pitch(MEDIUM) + math.ceil(width_of(".", MEDIUM, True)) + 3


# the same with the decimal point, for the oil pressure and the mixture
def pointed(color):
    return (written(text, MEDIUM, tens_width(), color, "r")
            for text in [*(f"{n}." for n in range(IDS.point_high + 1)), ""])


# the last two digits of a number in tens; its other digits are those of tens()
def wides():
    for color in (WHITE, AMBER, HOT):
        yield from (written(f"{n}0", MEDIUM, 2 * pitch(MEDIUM) + 2, color) for n in range(10))
    yield from (written(text, MEDIUM, 2 * pitch(MEDIUM) + 2, WHITE, "r") for text in (MINUS, "", "0"))


# how many images a range of numbers has: one each, one for no value and an empty one
def count(low, high):
    return high - low + 3


# one image for each text, then a minus for no value and an empty one
def numbers(texts, size, width, color, anchor="m"):
    return (written(text, size, width, color(text) if callable(color) else color, anchor)
            for text in [*texts, MINUS, ""])


def tenths(low, high):
    return (f"{n // 10}.{n % 10}" for n in range(low, high + 1))


def afr_targets():
    return numbers(tenths(IDS.afr_low, IDS.afr_high), TARGET_SIZE, TARGET_ROOM + 6, LIGHT, "l")


def rail_targets():
    step = 50 if US else 5
    return numbers((str(step * n) for n in range(IDS.rail_steps + 1)), TARGET_SIZE, RAIL_ROOM, LIGHT, "l")


IGNITION_WIDTH = 104


def advances():
    degrees = range(-IDS.advance_low, IDS.advance_high + 1)
    return numbers((f"{n}\u00b0".replace("-", MINUS) for n in degrees), IGNITION_SIZE, IGNITION_WIDTH, WHITE)


def fuels(size, width, anchor="m"):
    return numbers((str(n) for n in range(IDS.ron_low, IDS.ron_high + 1)), size, width, WHITE, anchor)


def retards():
    texts = [f"{MINUS if n else ''}{n / 2:.1f}\u00b0" for n in range(IDS.retard_steps + 1)]
    return numbers(texts, IGNITION_SIZE, IGNITION_WIDTH,
                   lambda text: severity(float(text[1:-1])) if text.startswith(MINUS) and len(text) > 1 else WHITE)


VOLTS_WIDTH, RON_WIDTH, SLOPE_WIDTH = 4 * pitch(STRIP_SIZE), 2 * pitch(STRIP_SIZE) + 2, 3 * pitch(STRIP_SIZE)


def volts():
    return numbers(tenths(IDS.volts_low, IDS.volts_high), STRIP_SIZE, VOLTS_WIDTH, WHITE, "r")


# without its sign: tenths of a percent, then whole ones as on a road sign
def slopes():
    texts = [*tenths(0, IDS.slope_whole - 1), *(str(n) for n in range(IDS.slope_whole // 10, IDS.slope_high + 1))]
    return numbers(texts, STRIP_SIZE, SLOPE_WIDTH, WHITE, "r")


# a number and its smaller percent sign; without a left edge the two are centred
def percentage(percent, size, unit, width, color, left=None):
    above, below = reach(size)
    sheet, text = Sheet(width, above + below), str(percent)
    if left is None:
        left = (width - width_of(text, size, True) - 3 - width_of("%", unit)) / 2
    left += sheet.text(left, above, text, size, color, bold=True)
    sheet.text(left + 3, above, "%", unit, UNIT)
    return sheet.image


PERCENT_WIDTH = 70


# the pedal position, then a minus for no value
def percents():
    for percent in range(101):
        yield percentage(percent, PEDAL_SIZE, 25, PERCENT_WIDTH, WHITE)
    yield written(MINUS, PEDAL_SIZE, PERCENT_WIDTH, WHITE)


WASTEGATE_WIDTH = 3 * pitch(UNDER_SIZE) + 26


# the positions, one for no value and an empty one, then the shut ones in amber
def wastegates():
    steps = range(IDS.wastegate_steps + 1)
    for step in steps:
        yield percentage(5 * step, UNDER_SIZE, UNDER_UNIT, WASTEGATE_WIDTH, WHITE, 1)
    for text in (MINUS, ""):
        yield written(text, UNDER_SIZE, WASTEGATE_WIDTH, WHITE, "l")
    for step in range(IDS.wastegate_shut_pct // 5 + 1):
        yield percentage(5 * step, UNDER_SIZE, UNDER_UNIT, WASTEGATE_WIDTH, AMBER, 1)


def gears():
    _, _, width, height = GEAR_BOX
    for text in [MINUS, *"NRP123456789", ""]:
        sheet = Sheet(width, height)
        color = AMBER if text == "R" else LIGHT if text.isdigit() else WHITE
        sheet.text(width / 2, GEAR_BASE - GEAR_BOX[1], text, GEAR_SIZE, color, "m", True)
        yield sheet.image
