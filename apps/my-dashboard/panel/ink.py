# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# how every image is drawn: one colour at a time at four times the size, its soft edge in the alpha channel only
import functools
import math
import os
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

FINE = 4
# Bahnschrift comes with Windows: weight and width of the names and of the numbers
FONT = Path(os.environ.get("WINDIR", "C:/Windows"), "Fonts", "bahnschrift.ttf")
NAMES, NUMBERS = [440, 75], [600, 75]
MINUS = "\u2013"  # Bahnschrift has no minus sign


@functools.lru_cache(None)
def face(size, bold=False):
    if not FONT.is_file():
        raise SystemExit(f"{FONT} is missing: the panel is drawn with this font of Windows")
    font = ImageFont.truetype(FONT, size * FINE)
    font.set_variation_by_axes(NUMBERS if bold else NAMES)
    return font


def width_of(text, size, bold=False, spacing=0):
    return sum(face(size, bold).getlength(char) for char in text) / FINE + spacing * max(len(text) - 1, 0)


# from one digit of a number to the next, the same for all of them
def pitch(size):
    return round(width_of("0", size, True))


def mix(a, b, part):
    pairs = zip(*([int(color[i:i + 2], 16) for i in (1, 3, 5)] for color in (a, b)))
    return "#" + "".join(f"{round(low + (high - low) * part):02x}" for low, high in pairs)


class Sheet:
    def __init__(self, width, height):
        self.image = Image.new("RGBA", (width, height))

    # shape gets a pen on a mask and the function that turns the sheet's coordinates into the mask's
    def paint(self, color, shape, box=None):
        width, height = self.image.size
        x0, y0, x1, y1 = box or (0, 0, width, height)
        x0, y0, x1, y1 = max(math.floor(x0), 0), max(math.floor(y0), 0), min(math.ceil(x1), width), \
            min(math.ceil(y1), height)
        mask = Image.new("L", ((x1 - x0) * FINE, (y1 - y0) * FINE))
        shape(ImageDraw.Draw(mask), lambda x, y: ((x - x0) * FINE, (y - y0) * FINE))
        self.lay(color, mask.resize((x1 - x0, y1 - y0), Image.Resampling.BOX), (x0, y0))

    # clear pixels are left without a colour, which packs better
    def lay(self, color, mask, at):
        solid = Image.new("RGB", mask.size, color)
        solid.putalpha(mask)
        self.image.alpha_composite(
            Image.composite(solid, Image.new("RGBA", mask.size), mask.point(lambda alpha: 255 if alpha else 0)), at)

    # returns the width of the text
    def text(self, x, base, text, size, color, anchor="l", bold=False, spacing=0):
        wide = width_of(text, size, bold, spacing)
        left = x - {"l": 0, "m": wide / 2, "r": wide}[anchor]

        def shape(pen, at):
            place = left
            for char in text:
                pen.text(at(place, base), char, 255, font=face(size, bold), anchor="ls")
                place += width_of(char, size, bold) + spacing
        if text.strip():
            self.paint(color, shape, (left - 2, base - size, left + wide + 2, base + size / 3))
        return wide

    # the names on the panel
    def name(self, x, base, text, size, color, anchor="l"):
        return self.text(x, base, text, size, color, anchor, spacing=0.3)

    def polygons(self, color, shapes):
        def shape(pen, at):
            for points in shapes:
                pen.polygon([at(*point) for point in points], 255)
        self.paint(color, shape)

    # x, y, width and height of each
    def rects(self, color, boxes):
        self.polygons(color, [[(x, y), (x + w, y), (x + w, y + h), (x, y + h)] for x, y, w, h in boxes])

    def rounded(self, color, box, radius):
        def shape(pen, at):
            x, y, w, h = box
            right, bottom = at(x + w, y + h)
            pen.rounded_rectangle((*at(x, y), right - 1, bottom - 1), radius * FINE, 255)
        self.paint(color, shape)

    def disc(self, x, y, radius, color):
        self.paint(color, lambda pen, at: pen.ellipse((*at(x - radius, y - radius), *at(x + radius, y + radius)), 255),
                   (x - radius - 1, y - radius - 1, x + radius + 1, y + radius + 1))


# polygons draw their far edge as well, so a segment ends a quarter of a pixel early
def bar(x, y, w, h, tilt=0):
    far, low = x + w - 1 / FINE, y + h - 1 / FINE
    return [(x + tilt, y), (far + tilt, y), (far, low), (x, low)]


# a segment of a ring between two angles in degrees
def sector(cx, cy, inner, outer, start, end):
    angles = [math.radians(start + (end - start) * i / 6) for i in range(7)]
    points = [(cx + outer * math.cos(a), cy + outer * math.sin(a)) for a in angles]
    return points + [(cx + inner * math.cos(a), cy + inner * math.sin(a)) for a in reversed(angles)]
