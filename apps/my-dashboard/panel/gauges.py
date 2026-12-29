# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# the images of what moves without being a number: engine speed bar, boost arc and its mark, pedals, retard columns
import math

from PIL import Image

from ids import IDS
from ink import MINUS, Sheet, bar, mix, sector
from theme import *


def rpm_color(i, cold):
    if i >= IDS.rpm_red:
        return RED
    if cold and i * IDS.rpm_full >= IDS.rpm_cold_line * IDS.rpm_segments:
        return AMBER
    return M_BLUE if i >= IDS.rpm_blue else LIGHT if i >= IDS.rpm_light else WHITE


def rpm_left(i):
    _, _, width, _ = RPM_BAR
    return i * (width - RPM_TILT + RPM_GAP) / IDS.rpm_segments


# the segments from first to before last; the coloured ones keep a trace of their colour while they are off,
# and dark is the other half of the flashing
def rpm_part(first, last, cold=False, dark=False):
    _, _, _, height = RPM_BAR
    origin = math.floor(rpm_left(first))
    size = math.ceil(rpm_left(last) - RPM_GAP + RPM_TILT) - origin, height
    for level in range(last - first + 1):
        shades = {}
        for i in range(first, last):
            color = rpm_color(i, cold)
            if i >= first + level:
                color = mix(TRACK, color, 0.24) if color != WHITE else TRACK
            elif dark:
                color = mix(TRACK, color, 0.4)
            shades.setdefault(color, []).append(
                bar(rpm_left(i) - origin, 0, rpm_left(1) - RPM_GAP, height, RPM_TILT))
        sheet = Sheet(*size)
        for color, shapes in shades.items():
            sheet.polygons(color, shapes)
        yield sheet.image


def rpm_parts():
    return (0, IDS.rpm_light), (IDS.rpm_light, IDS.rpm_red), (IDS.rpm_red, IDS.rpm_segments)


# where the arc's images lie, with room for the mark
def arc_box():
    (cx, cy), reach = ARC_CENTRE, ARC_OUTER + 6
    return cx - reach, cy - reach, 2 * reach, reach + ARC_OUTER // 2 + 8


def arc_segment(i, left=0, top=0):
    step = ARC_SWEEP / IDS.arc_segments
    start = ARC_START + i * step
    return sector(ARC_CENTRE[0] - left, ARC_CENTRE[1] - top, ARC_INNER, ARC_OUTER, start, start + step - ARC_GAP)


# only the lit segments: the dark ones are in the backdrop, which keeps these images small
def arcs():
    left, top, width, height = arc_box()
    third = IDS.arc_segments // 3
    for level in range(IDS.arc_segments + 1):
        sheet = Sheet(width, height)
        for k, color in enumerate((LIGHT, M_BLUE, RED)):
            lit = range(k * third, min((k + 1) * third, level))
            if lit:
                sheet.polygons(color, [arc_segment(i, left, top) for i in lit])
        yield sheet.image


# the boost that the DME asks for: a white line across the arc with a dark rim, and a last image without it
def markers():
    left, top, width, height = arc_box()
    cx, cy = ARC_CENTRE[0] - left, ARC_CENTRE[1] - top
    for step in range(IDS.marker_steps + 1):
        angle = math.radians(ARC_START + ARC_SWEEP * step / IDS.marker_steps)
        x, y = math.cos(angle), math.sin(angle)
        sheet = Sheet(width, height)
        for half, color in ((4, "#05080d"), (1.7, WHITE)):
            sheet.polygons(color, [[(cx + r * x - side * y, cy + r * y + side * x) for r, side in (
                (ARC_INNER - 4, -half), (ARC_OUTER + 4, -half), (ARC_OUTER + 4, half), (ARC_INNER - 4, half))]])
        yield sheet.image
    yield Image.new("RGBA", (width, height))


# the throttle's column, filled from the bottom
def throttle():
    count = IDS.throttle_segments
    step = PEDAL_HEIGHT / count
    boxes = [(0, PEDAL_HEIGHT - (i + 1) * step, PEDAL_WIDTH, step - 2) for i in range(count)]
    for level in range(count + 1):
        sheet = Sheet(PEDAL_WIDTH, PEDAL_HEIGHT)
        for color, part in ((WHITE, boxes[:level]), (TRACK, boxes[level:])):
            if part:
                sheet.rects(color, part)
        yield sheet.image


# the car only says whether the brake is pressed, so it is a lamp; the last image is for no answer
def brake():
    _, _, width, height = BRAKE_BOX
    for color, text, ink in ((TRACK, "Brake", INK), (RED, "Brake", "#ffffff"), (TRACK, MINUS, WHITE)):
        sheet = Sheet(width, height)
        sheet.rounded(color, (0, 0, width, height), 7)
        if color == TRACK:
            sheet.rounded("#111826", (1.5, 1.5, width - 3, height - 3), 5.5)
        sheet.name(width / 2, height / 2 + 10, text, 29, ink, "m")
        yield sheet.image


def severity(degrees):
    return HOT if degrees >= IDS.retard_hot else AMBER if degrees >= IDS.retard_warn else WHITE


# the segments of one cylinder's column, from the top
def cylinder(x, y, level):
    return [(x, y + i * BAR_STEP, BAR_WIDTH, BAR_STEP - 2) for i in range(level)]


# two cylinders side by side for every pair of levels
def retard_columns():
    for left in range(IDS.bar_levels + 1):
        for right in range(IDS.bar_levels + 1):
            sheet = Sheet(BAR_PITCH + BAR_WIDTH, IDS.bar_levels * BAR_STEP - 2)
            for x, level in ((0, left), (BAR_PITCH, right)):
                if level:
                    sheet.rects(severity(level), cylinder(x, 0, level))
            yield sheet.image
