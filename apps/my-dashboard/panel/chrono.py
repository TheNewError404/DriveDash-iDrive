# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# the symbol of the button that opens Chrono, and the widgets of its three pictures
import math

from PIL import Image

from ids import IDS
from ink import Sheet
from page_xml import BESIDE, Spot, image_widget
from theme import HEIGHT, ORIGIN, PANEL_WIDTH, WHITE

ICON, NOTICE, GREY = 48, (520, 80), "#93a1b2"
# left and width of each picture, as in chrono/view.hpp's parts; the right one has no room beside the split screen
PARTS = (0, 354), (354, 326), (680, 354)


# a stopwatch as large as the flag beside it, drawn thick for a small button
def stopwatch():
    sheet, x, y, r = Sheet(ICON, ICON), 24, 27.5, 16
    turn = lambda angle, away: (x + away * math.cos(math.radians(angle)), y + away * math.sin(math.radians(angle)))

    def shape(pen, at):
        def line(a, b, width):
            pen.line([at(*a), at(*b)], 255, round(width * 4))
            for px, py in (a, b):
                left, top = at(px - width / 2, py - width / 2)
                pen.ellipse((left, top, left + width * 4, top + width * 4), 255)
        pen.ellipse((*at(x - r, y - r), *at(x + r, y + r)), 255)
        pen.ellipse((*at(x - r + 3.2, y - r + 3.2), *at(x + r - 3.2, y + r - 3.2)), 0)
        line((x, y - r - 2), (x, y - r - 5), 3.4)
        line((x - 4.5, y - r - 6), (x + 4.5, y - r - 6), 3.6)
        line(turn(-48, r + 2), turn(-48, r + 4.5), 3.4)
        line((x, y), turn(-50, r - 7), 3)
        for angle in (0, 90, 180, 270):
            line(turn(angle, r - 5.2), turn(angle, r - 6), 1.6)
        pen.ellipse((*at(x - 2.4, y - 2.4), *at(x + 2.4, y + 2.4)), 255)
    sheet.paint(WHITE, shape)
    return sheet.image


# in the order of page/ids.hpp: before the first picture, when there will be none, and nothing
def notices():
    for text in ("Starting...", "This page is off"):
        sheet = Sheet(*NOTICE)
        sheet.name(NOTICE[0] / 2, 52, text, 38, GREY, "m")
        yield sheet.image
    yield Image.new("RGBA", NOTICE)


# a page's four widgets: its pictures, and the notice over them
def spots(picture, notice):
    all_ = [(picture + i, left, 0, (width, HEIGHT), left if left + width <= BESIDE else None)
            for i, (left, width) in enumerate(PARTS)]
    return [*all_, (notice, (PANEL_WIDTH - NOTICE[0]) // 2, (HEIGHT - NOTICE[1]) // 2, NOTICE,
                    (BESIDE - NOTICE[0]) // 2)]


# each with its model, its place, its size and its left edge beside the split screen, None where it has no room
def place(tree, state, widgets):
    components = tree.find(f".//toolbarHmiState[@id='{state}']/components")
    for model, x, y, size, split in widgets:
        top = y + ORIGIN[1]
        beside = None if split is None else (split + ORIGIN[0], top)
        image_widget(components, model, Spot(0, size, (x + ORIGIN[0], top), beside))


def add_widgets(tree):
    place(tree, IDS.chrono_state, spots(IDS.chrono_picture, IDS.chrono_notice))
