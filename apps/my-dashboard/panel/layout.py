# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# the dashboard's image database and the fixed position of each model
from concurrent.futures import ThreadPoolExecutor
import math
from pathlib import Path

import art
import chrono, gauges
from ids import IDS, US
import numerals
from page_xml import Page
from png import encode
import status
from theme import *

BLANK = 11
# the soft edges in 17 steps: the eye cannot tell, and the images ZIP gets smaller
EDGES = [round(alpha / 17) * 17 for alpha in range(256)]


class Panel(Page):
    def __init__(self):
        super().__init__(Path(__file__).resolve().parents[1] / "page/template.xml", (PANEL_WIDTH, HEIGHT), ORIGIN)

    def add(self, base, images):
        super().add(base, (self.packed(image) for image in images))

    @staticmethod
    def packed(image):
        image.putalpha(image.getchannel("A").point(EDGES))
        return image

    def generate(self, target):
        self.add_backdrops()
        self.add_gauges()
        self.add_numbers()
        self.place_backdrops()
        self.top_zone()
        self.boost()
        self.tiles()
        self.pedals()
        self.ignition()
        for model, image, left, low, high in (
                (IDS.model_volts, IDS.img_volts, status.volts_at(), IDS.volts_low, IDS.volts_high),
                (IDS.model_ron, IDS.img_ron, status.ron_at(), IDS.ron_low, IDS.ron_high),
                (IDS.model_slope, IDS.img_slope, status.slope_at(), 0, IDS.slope_last)):
            self.at(model, image + self.empty(low, high), left, STRIP_BASE, STRIP_SIZE)
        self.at(IDS.model_slope_sign, IDS.img_slope_sign + IDS.slope_none, status.sign_at(), STRIP_BASE, STRIP_SIZE)
        self.place(IDS.model_track, IDS.img_track, *TRACK_BOX[:2])
        self.place(IDS.model_status, IDS.img_status, *STATUS_BOX[:2])
        self.beside_split_screen()
        return self.save(target)

    # writes the description and gives the number and the PNG file of each image
    def save(self, target):
        self.draw_widgets()
        chrono.add_widgets(self.tree)
        target.write_bytes(self.description())
        # zlib leaves Python to the other threads while it packs
        with ThreadPoolExecutor(8) as pool:
            yield from zip(self.images, pool.map(encode, self.images.values()))

    def add_backdrops(self):
        mains, sides = zip(*(art.layers(view) for view in ("live", "max", "red")))
        self.add(IDS.img_back, mains)
        self.add(IDS.img_side, sides)

    def add_gauges(self):
        low, mid, high = gauges.rpm_parts()
        self.add(IDS.img_rpm_low, gauges.rpm_part(*low))
        self.add(IDS.img_rpm_mid, gauges.rpm_part(*mid))
        self.add(IDS.img_rpm_mid_cold, gauges.rpm_part(*mid, cold=True))
        self.add(IDS.img_rpm_mid_dark, [*gauges.rpm_part(*mid, dark=True)][-1:])  # full whenever it flashes
        self.add(IDS.img_rpm_high, gauges.rpm_part(*high))
        self.add(IDS.img_rpm_high_dark, gauges.rpm_part(*high, dark=True))
        self.add(IDS.img_arc, gauges.arcs())
        self.add(IDS.img_marker, gauges.markers())
        self.add(IDS.img_throttle, gauges.throttle())
        self.add(IDS.img_brake, gauges.brake())
        self.add(IDS.img_bars, gauges.retard_columns())

    def add_numbers(self):
        for base, color in ((IDS.img_large, WHITE), (IDS.img_large_red, RED)):
            self.add(base, numerals.leading_digits(LARGE, color))
        self.add(IDS.img_boost, numerals.digits(BOOST_SIZE, WHITE))
        self.add(IDS.img_target, numerals.digits(UNDER_SIZE, LIGHT))
        for base, color in ((IDS.img_tile_white, WHITE), (IDS.img_tile_cold, COLD), (IDS.img_tile_warn, AMBER),
                            (IDS.img_tile_hot, HOT)):
            self.add(base, numerals.last_digits(MEDIUM, color))
        for base, color in ((IDS.img_tens_white, WHITE), (IDS.img_tens_cold, COLD), (IDS.img_tens_warn, AMBER),
                            (IDS.img_tens_hot, HOT)):
            self.add(base, numerals.tens(color))
        for base, images in (
                (IDS.img_point_white, numerals.pointed(WHITE)), (IDS.img_point_hot, numerals.pointed(HOT)),
                (IDS.img_gear, numerals.gears()), (IDS.img_percent, numerals.percents()),
                (IDS.img_wastegate, numerals.wastegates()), (IDS.img_rail_target, numerals.rail_targets()),
                (IDS.img_afr, numerals.afr_targets()), (IDS.img_advance, numerals.advances()),
                (IDS.img_fuel, numerals.fuels(IGNITION_SIZE, numerals.IGNITION_WIDTH)),
                (IDS.img_retard, numerals.retards()), (IDS.img_volts, numerals.volts()),
                (IDS.img_status, status.images()), (IDS.img_slope, numerals.slopes()),
                (IDS.img_slope_sign, status.signs()), (IDS.img_notice, chrono.notices()),
                (IDS.img_stopwatch, [chrono.stopwatch()]), (IDS.img_track, status.track()),
                (IDS.img_ron, numerals.fuels(STRIP_SIZE, numerals.RON_WIDTH, "l")),
                *([(IDS.img_wide, numerals.wides())] if US else [])):
            self.add(base, images)

    @staticmethod
    def empty(low, high):
        return numerals.count(low, high) - 1

    # a number's image by its left edge and baseline
    def at(self, model, image, left, base, size):
        self.place(model, image, round(left), math.ceil(base) - numerals.reach(size)[0])

    # model + 0 is the last digit, as the page's number selection expects; a digit has a pixel to spare on each side
    def cells(self, model, image, right, base, size, count, point=0):
        for i, left in enumerate(cells(right, size, count, point)):
            self.at(model + i, image + BLANK, left - 1, base, size)

    # the last digit, and all the others as one image beside it
    def pair(self, model, right, base):
        pointed = model == IDS.model_afr or model == IDS.model_oil_pressure and not US
        self.cells(model, IDS.img_tile_white, right, base, MEDIUM, 1)
        first = IDS.img_point_white + IDS.point_high + 1 if pointed else IDS.img_tens_white
        self.at(model + 1, first, right - pitch(MEDIUM) + 1 - numerals.tens_width(), base, MEDIUM)

    # a number in tens: its last two digits are one image
    def wide(self, model, right, base):
        self.at(model, IDS.img_wide + IDS.wide_blank, right - 2 * pitch(MEDIUM) - 1, base, MEDIUM)
        self.at(model + 1, IDS.img_tens_white, right - 2 * pitch(MEDIUM) + 1 - numerals.tens_width(), base, MEDIUM)

    # before every other image, so that they cover none
    def place_backdrops(self):
        self.place(IDS.model_back, IDS.img_back, 0, 0)
        self.place(IDS.model_side_back, IDS.img_side, SIDE_LEFT, 0)

    def top_zone(self):
        for i, (image, (first, _)) in enumerate(zip((IDS.img_rpm_low, IDS.img_rpm_mid, IDS.img_rpm_high),
                                                    gauges.rpm_parts())):
            self.place(IDS.model_rpm_bar + i, image, RPM_BAR[0] + math.floor(gauges.rpm_left(first)), RPM_BAR[1])
        self.cells(IDS.model_rpm, IDS.img_large, RPM_RIGHT, TOP_BASE, LARGE, 4)
        self.cells(IDS.model_speed, IDS.img_large, SPEED_RIGHT, TOP_BASE, LARGE, 3)
        self.place(IDS.model_gear, IDS.img_gear + IDS.gear_blank, *GEAR_BOX[:2])
        self.pair(IDS.model_torque, in_line(TORQUE_CENTRE, TORQUE_UNIT), TOP_BASE)
        self.pair(IDS.model_power, in_line(POWER_CENTRE, "hp"), TOP_BASE)

    def boost(self):
        self.place(IDS.model_arc, IDS.img_arc, *gauges.arc_box()[:2])
        self.place(IDS.model_marker, IDS.img_marker + IDS.marker_steps + 1, *gauges.arc_box()[:2])
        self.cells(IDS.model_boost, IDS.img_boost, BOOST_RIGHT, BOOST_BASE, BOOST_SIZE, 3, BOOST_PLACES)
        self.cells(IDS.model_boost_target, IDS.img_target, UNDER_TARGET, UNDER_BASE, UNDER_SIZE, 3, BOOST_PLACES)
        self.at(IDS.model_wastegate, IDS.img_wastegate + self.empty(0, IDS.wastegate_steps), WASTEGATE_LEFT - 1,
                UNDER_BASE, UNDER_SIZE)

    def tiles(self):
        for i, model in enumerate((IDS.model_oil, IDS.model_oil_pressure, IDS.model_coolant, IDS.model_gearbox,
                                   IDS.model_iat, IDS.model_exhaust, IDS.model_rail, IDS.model_afr)):
            column, row = divmod(i, 4)
            draw = self.wide if US and model in (IDS.model_exhaust, IDS.model_rail) else self.pair
            draw(model, COLUMNS[column] + VALUE, TOP + ROW * row + NUMBER_BASE)
        for row, model, image, low, high, left in (
                (2, IDS.model_rail_target, IDS.img_rail_target, 0, IDS.rail_steps, RAIL_LEFT),
                (3, IDS.model_afr_target, IDS.img_afr, IDS.afr_low, IDS.afr_high, TARGET_LEFT)):
            self.at(model, image + self.empty(low, high), COLUMNS[1] + left - 1,
                    TOP + ROW * row + UNDER_NAME_BASE, TARGET_SIZE)

    def pedals(self):
        self.place(IDS.model_throttle, IDS.img_throttle, PEDAL - PEDAL_WIDTH // 2, PEDAL_TOP)
        self.at(IDS.model_percent, IDS.img_percent + 101, PEDAL - numerals.PERCENT_WIDTH // 2, PEDAL_BASE,
                PEDAL_SIZE)
        self.place(IDS.model_brake, IDS.img_brake + 2, *BRAKE_BOX[:2])

    def ignition(self):
        left = IGNITION - numerals.IGNITION_WIDTH // 2
        self.at(IDS.model_advance, IDS.img_advance + self.empty(-IDS.advance_low, IDS.advance_high), left,
                ADVANCE_BASE, IGNITION_SIZE)
        for i in range(3):
            self.place(IDS.model_bars + i, IDS.img_bars, BARS_LEFT + 2 * BAR_PITCH * i, BARS_TOP)
        self.at(IDS.model_retard, IDS.img_retard + self.empty(0, IDS.retard_steps), left, RETARD_BASE, IGNITION_SIZE)

    # what lies right of the main layer has no room there; the bar goes as a whole, since half of it would mislead
    def beside_split_screen(self):
        gone = {IDS.model_side_back}
        for first, end in ((IDS.model_rpm_bar, IDS.model_rpm), (IDS.model_speed, IDS.model_gear),
                           (IDS.model_power, IDS.model_arc), (IDS.model_iat, IDS.model_throttle),
                           (IDS.model_advance, IDS.model_volts)):
            gone |= {*range(first, end)}
        strip = {*range(IDS.model_volts, IDS.model_end)} - {IDS.model_track}
        self.keep_beside([model for model in self.spots if model not in gone | strip])
        self.keep_beside(strip, min(MAIN_WIDTH - STATUS_BOX[0] - STATUS_BOX[2], 0))
