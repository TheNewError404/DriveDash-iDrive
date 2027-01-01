# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# the static backdrop in two layers: the one that split screen keeps and the one beside it
from ids import IDS, US
import icons
from ink import Sheet
import gauges
from theme import *

# four tiles a column, top to bottom, the left column first
TILES = (("oil_temp", "Oil T", HEAT), ("oil_can", "Oil P", PRESSURE), ("coolant", "Coolant", HEAT),
         ("gearbox", "ATF", HEAT), ("air", "IAT", HEAT), ("exhaust", "EGT", HEAT),
         ("rail", "Rail", PRESSURE), ("mixture", "AFR", ":1"))
TARGETS = ("Rail", "AFR")


def gear_frame(sheet):
    sheet.rounded(M_BLUE, GEAR_BOX, 9)
    x, y, w, h = GEAR_BOX
    sheet.rounded("#111826", (x + 2, y + 2, w - 4, h - 4), 7)


# the units of the top line name its values: only a torque is in Nm or lb-ft, only a power in hp
def top_unit(sheet, right, unit, best):
    sheet.text(right + UNIT_GAP, TOP_BASE, unit, END_NAME, AMBER if best else UNIT)


def header(sheet, best):
    top_unit(sheet, RPM_RIGHT, "rpm", best)
    if best:  # a gear has no maximum
        for text, base in (("Session", TOP_BASE - 26), ("max", TOP_BASE)):
            sheet.name(MIDDLE, base, text, END_NAME, AMBER, "m")
    else:
        gear_frame(sheet)
    top_unit(sheet, in_line(TORQUE_CENTRE, TORQUE_UNIT), TORQUE_UNIT, best)


def scale(sheet, best):
    x, _, width, _ = RPM_BAR
    for k in range(1, IDS.rpm_full // 1000 + 1):
        sheet.text(x + (width - RPM_TILT) * k * 1000 / IDS.rpm_full + 1, RPM_SCALE, str(k), 23,
                   HOT if k * 1000 >= IDS.rpm_shift else UNIT, "m")
    top_unit(sheet, in_line(POWER_CENTRE, "hp"), "hp", best)
    top_unit(sheet, SPEED_RIGHT, SPEED_UNIT, best)


# the target's number belongs to its model
def tile(sheet, i, best):
    symbol, text, unit = TILES[i]
    column, row = divmod(i, 4)
    x, top = COLUMNS[column], TOP + ROW * row
    line, second = top + ROW - 4, best or text in TARGETS
    sheet.rects(LINE, [(x, line, TILE, 1)])
    sheet.rects(LIGHT, [(x, line - 1, SYMBOL, 2)])
    high = round(SYMBOL * icons.HEIGHT / icons.WIDTH)
    sheet.lay(ICON, icons.mask(symbol, SYMBOL), (x, top + (ROW - 5 - high) // 2 + 1))
    sheet.name(x + NAME_LEFT, top + (UPPER_BASE if second else NAME_BASE), text, NAME_SIZE, INK)
    sheet.text(x + VALUE + 3, top + NUMBER_BASE, unit, SMALL, UNIT)
    if best:
        sheet.text(x + NAME_LEFT, top + UNDER_NAME_BASE, "min" if text == "Oil P" else "max", SMALL, AMBER)
    elif second and not (US and text == "Rail"):
        sheet.text(x + NAME_LEFT, top + UNDER_NAME_BASE, "TGT", SMALL, LIGHT)


def pedals(sheet):
    sheet.name(PEDAL, SIDE_NAME_BASE, "Gas", SIDE_NAME, INK, "m")


def boost(sheet, best):
    centre = MIDDLE - 18
    wide = sheet.name(centre, BOOST_NAME, "Boost", 36, AMBER if best else INK, "m")
    sheet.text(centre + wide / 2 + 6, BOOST_NAME, PRESSURE, SMALL, UNIT)
    sheet.polygons(TRACK, [gauges.arc_segment(i) for i in range(IDS.arc_segments)])
    sheet.text(point_at(BOOST_RIGHT, BOOST_SIZE, BOOST_PLACES), BOOST_BASE, ".", BOOST_SIZE, WHITE, bold=True)
    if best:
        return
    sheet.name(UNDER_TARGET - UNDER_NUMBER - 7, UNDER_BASE, "TGT", UNDER_NAME, LIGHT, "r")
    sheet.text(point_at(UNDER_TARGET, UNDER_SIZE, BOOST_PLACES), UNDER_BASE, ".", UNDER_SIZE, LIGHT, bold=True)
    sheet.name(WASTEGATE_NAME, UNDER_BASE, "WG", UNDER_NAME, INK)


# the dark segments of the six columns, and the names over and under them
def ignition(sheet, best):
    color = AMBER if best else INK
    sheet.name(IGNITION, SIDE_NAME_BASE, "RON" if best else "Timing", SIDE_NAME, color, "m")
    sheet.name(IGNITION, RETARD_NAME, "Corr", SIDE_NAME, color, "m")
    sheet.rects(TRACK, [box for cylinder in range(6) for box in
                      gauges.cylinder(BARS_LEFT + cylinder * BAR_PITCH, BARS_TOP, IDS.bar_levels)])


# red puts a wash under an alarm; both layers lie on the whole panel and only share its places
def layers(view):
    main, side = Sheet(MAIN_WIDTH, HEIGHT), Sheet(PANEL_WIDTH, HEIGHT)
    best = view == "max"
    if view == "red":
        main.image.paste((231, 34, 46, 71), (0, 0, MAIN_WIDTH, HEIGHT))
        side.image.paste((231, 34, 46, 71), (MAIN_WIDTH, 0, PANEL_WIDTH, HEIGHT))
    header(main, best)
    for i in range(4):
        tile(main, i, best)
        tile(side, 4 + i, best)
    pedals(main)
    boost(main, best)
    scale(side, best)
    ignition(side, best)
    return main.image, side.image.crop((SIDE_LEFT, 0, PANEL_WIDTH, HEIGHT))
