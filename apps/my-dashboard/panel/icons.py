# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# the symbols beside the names: one family with the same line, round ends and a box of 34 by 30
import functools
import math

from PIL import Image, ImageDraw

WIDTH, HEIGHT, FINE, STROKE = 34, 30, 16, 2.1


class Pen:
    def __init__(self):
        self.mask = Image.new("L", (WIDTH * FINE, HEIGHT * FINE))
        self.draw = ImageDraw.Draw(self.mask)

    def path(self, points, width=STROKE, ink=255):
        scaled = [(x * FINE, y * FINE) for x, y in points]
        self.draw.line(scaled, ink, round(width * FINE), joint="curve")
        r = width * FINE / 2
        for x, y in scaled:
            self.draw.ellipse((x - r, y - r, x + r, y + r), ink)

    def closed(self, points, width=STROKE):
        self.path([*points, points[0], points[1]], width)

    def disc(self, x, y, r, ink=255):
        self.draw.ellipse([n * FINE for n in (x - r, y - r, x + r, y + r)], ink)

    def shape(self, points, ink=255):
        self.draw.polygon([(x * FINE, y * FINE) for x, y in points], ink)


def bend(cx, cy, r, start, end, steps=40):
    return [(cx + r * math.cos(math.radians(start + (end - start) * i / steps)),
             cy + r * math.sin(math.radians(start + (end - start) * i / steps))) for i in range(steps + 1)]


# a full drop: a disc with a tip whose sides touch it
def drop(p, cx, cy, r):
    a = math.degrees(math.acos(1 / 2.2))
    p.shape([(cx, cy - 2.2 * r), *bend(cx, cy, r, -90 + a, 270 - a)])


def thermometer(p, x, top, bulb):
    p.path([(x - 3, bulb - 4), (x - 3, top + 3), *bend(x, top + 3, 3, 180, 360), (x + 3, bulb - 4)])
    p.disc(x, bulb, 5)
    p.path([(x, top + 9), (x, bulb)], 1.9)


def oil_temp(p):
    thermometer(p, 8, 2, 22)
    drop(p, 24, 19.5, 5.6)


def oil_can(p):
    p.closed([(9, 12.5), (21, 12.5), (30, 7), (22.5, 24), (9, 24)])
    p.path([(9, 14.5), *bend(6, 17.2, 3.6, -80, -270, 24), (9, 21)])
    p.path([(15, 12), (15, 7.5)])
    p.path([(11, 7), (19, 7)], 2.4)
    drop(p, 30.8, 18.5, 2.3)


def swell(p, y, left, right):
    p.path([(x / 4, y - 1.7 * math.sin((x / 4 - 2) * math.pi / 5)) for x in range(4 * left, 4 * right + 1)], 1.9)


def coolant(p):
    thermometer(p, 17, 1, 17.5)
    for y in (5, 10):
        p.path([(23.5, y), (27.5, y)], 1.9)
    swell(p, 20, 2, 9)
    swell(p, 20, 25, 32)
    swell(p, 27, 2, 32)


def gearbox(p):
    points, teeth = [], 8
    for k in range(teeth):
        for turn, r in ((-15, 9.6), (-10, 13.2), (10, 13.2), (15, 9.6)):
            a = math.radians(k * 360 / teeth + turn + 22.5)
            points.append((17 + r * math.cos(a), 15 + r * math.sin(a)))
    p.closed(points)
    p.disc(17, 15, 5.2)
    p.disc(17, 15, 3.1, 0)


def air(p):
    p.path([(2, 10.5), (19, 10.5), *bend(19, 6.7, 3.8, 90, -150)])
    p.path([(2, 16), (26.5, 16), *bend(26.5, 11.4, 4.6, 90, -150)])
    p.path([(2, 21.5), (16, 21.5), *bend(16, 25.1, 3.6, -90, 130)])


def exhaust(p):
    p.path([(5.5, 5), *bend(22, 5.5, 16.5, 180, 90), (23, 22)])
    p.path([(14, 5), *bend(22, 5.5, 8, 180, 90), (23, 13.5)])
    p.path([(2, 4), (17.5, 4)], 2.6)
    p.path([(24, 10), (24, 25.5)], 2.6)
    p.path([(28.4, 14), (31.6, 17.7), (28.4, 21.4)])


# the rail with three injectors and their spray
def rail(p):
    p.closed([(2.5, 4), (31.5, 4), (31.5, 10.5), (2.5, 10.5)])
    for x in (8, 17, 26):
        p.path([(x, 11), (x, 17)], 4.4)
        p.path([(x, 17), (x, 20)], 2)
        for lean in (-2, 2):
            p.path([(x + lean * 0.75, 23.6), (x + lean * 1.3, 27)], 1.6)


def mixture(p):
    p.path([(7.5, 4), (10, 4), *bend(10, 8, 4, -90, -30, 12), (23, 23.4), *bend(25.6, 22, 3, 150, 60, 12)], 2.9)
    p.path([(15.6, 13.6), (8, 26.5)], 2.9)


def battery(p):
    p.closed([(4, 9), (30, 9), (30, 25), (4, 25)])
    for x in (10, 24):
        p.path([(x - 2, 5.6), (x + 2, 5.6)], 2.6)
    p.path([(8.5, 17), (13.5, 17)], 1.9)
    p.path([(20.5, 17), (25.5, 17)], 1.9)
    p.path([(23, 14.5), (23, 19.5)], 1.9)


SYMBOLS = {f.__name__: f for f in (oil_temp, oil_can, coolant, gearbox, air, exhaust, rail, mixture, battery)}


# the alpha channel of a symbol, by its name or by the function that draws it, as wide as asked
@functools.lru_cache(None)
def mask(symbol, width):
    pen = Pen()
    SYMBOLS.get(symbol, symbol)(pen)
    return pen.mask.resize((width, round(width * HEIGHT / WIDTH)), Image.Resampling.BOX)
