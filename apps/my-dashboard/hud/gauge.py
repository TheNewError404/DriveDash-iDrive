# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# the engine speed bar and the gear of the head-up display, drawn on the PC: curved as in BMW's M view
import functools
import math

import numpy as np
from PIL import Image, ImageDraw

SIZE = 250, 116
FINE = 6                         # samples for each pixel, for soft edges
WHITE, YELLOW, RED = (244, 246, 248), (255, 190, 30), (235, 36, 40)
TOP_RPM, READY_RPM, SHIFT_RPM = 8000, 5000, 5600
TOP, BEND = 21, 26               # how high the bar is, and the radius of its bend
LEFT, RIGHT, SLOPE = 2, 244, math.radians(29)
GEAR_X, GEAR_BASE, GEAR_HIGH = 74, 95, 33
NUMBER_HIGH = 10

# lengths of the rise, the bend and the straight part; 2000 rpm is in the middle of the bend
_CURVED = BEND * SLOPE
END = (RIGHT - LEFT - BEND * math.sin(SLOPE) + _CURVED / 2 * (math.cos(SLOPE) + 1)) / (math.cos(SLOPE) / 4 + 3 / 4)
RISE, FLAT = END / 4 - _CURVED / 2, END * 3 / 4 - _CURVED / 2
TURN_X, TURN_Y = RIGHT - FLAT, TOP + BEND


# the point of the upper line at a distance from the start, and the direction of the inside
def place(along):
    if along >= RISE + _CURVED:
        return TURN_X + along - RISE - _CURVED, TOP, 0, 1
    angle = SLOPE if along <= RISE else SLOPE - (along - RISE) / BEND
    inward = math.sin(angle), math.cos(angle)
    x, y = TURN_X - BEND * inward[0], TURN_Y - BEND * inward[1]
    back = max(RISE - along, 0)
    return x - back * math.cos(SLOPE), y + back * math.sin(SLOPE), *inward


def at(rpm):
    return END * rpm / TOP_RPM


# the distance of a mark, moved a little to fall on whole pixels
def tick(rpm):
    along = at(rpm)
    if rpm > 2000:
        along += round(place(along)[0]) - place(along)[0]
    return min(max(along, 1), END - 1)


# for each sample: how far along the bar it is, and how far below the upper line
def grid():
    y, x = (np.mgrid[0:SIZE[1] * FINE, 0:SIZE[0] * FINE] + 0.5) / FINE
    along, under = RISE + _CURVED + x - TURN_X, y - TOP
    angle = np.arctan2(TURN_X - x, TURN_Y - y)
    curve = (angle > 0) & (angle <= SLOPE) & (y < TURN_Y)
    along = np.where(curve, RISE + (SLOPE - angle) * BEND, along)
    under = np.where(curve, BEND - np.hypot(x - TURN_X, y - TURN_Y), under)
    foot_x, foot_y, in_x, in_y = place(0)
    slant = ~curve & (x < TURN_X)
    along = np.where(slant, (x - foot_x) * in_y - (y - foot_y) * in_x, along)
    under = np.where(slant, (x - foot_x) * in_x + (y - foot_y) * in_y, under)
    return np.where(slant & (along > RISE + 0.01), -99, along), under


# wide square digits: lines inside a box, (0, 0) at the top left
_L, _R, _M = 0, 1, 0.5
_BOWL = [(_L, 1), (_L, 0), (_R, 0), (_R, 0.56), (_L, 0.56)]
SIGNS = {
    "0": [[(_L, _M), (_L, 0), (_R, 0), (_R, 1), (_L, 1), (_L, _M)]], "1": [[(0.3, 0), (0.72, 0), (0.72, 1)]],
    "2": [[(_L, 0), (_R, 0), (_R, _M), (_L, _M), (_L, 1), (_R, 1)]],
    "3": [[(_L, 0), (_R, 0), (_R, 1), (_L, 1)], [(0.2, _M), (_R, _M)]],
    "4": [[(_L, 0), (_L, 0.68), (1.06, 0.68)], [(0.74, 0.22), (0.74, 1)]],
    "5": [[(_R, 0), (_L, 0), (_L, _M), (_R, _M), (_R, 1), (_L, 1)]],
    "6": [[(_R, 0), (_L, 0), (_L, 1), (_R, 1), (_R, _M), (_L, _M)]],
    "7": [[(_L, 0), (_R, 0), (_R, 0.25), (0.45, 1)]],
    "8": [[(_L, _M), (_L, 0), (_R, 0), (_R, 1), (_L, 1), (_L, _M), (_R, _M)]],
    "P": [_BOWL], "R": [_BOWL, [(0.45, 0.56), (_R, 1)]], "N": [[(_L, 1), (_L, 0), (_R, 1), (_R, 0)]],
    "–": [[(0.1, _M), (0.9, _M)]],
}


# the corners of a line become small curves
def softened(points, radius):
    path = [points[0]]
    for before, corner, after in zip(points, points[1:], points[2:]):
        sides = [math.dist(corner, other) for other in (before, after)]
        reach = min(radius, *(side / 2 for side in sides))
        start, end = ([c + (o - c) * reach / side for c, o in zip(corner, other)]
                      for other, side in zip((before, after), sides))
        for i in range(9):
            t = i / 8
            path.append(tuple((1 - t) ** 2 * s + 2 * t * (1 - t) * c + t * t * e
                              for s, c, e in zip(start, corner, end)))
    return [*path, points[-1]]


@functools.lru_cache(None)
def sign(text, high):
    fine, line = FINE * 2, round(high * 0.21)
    image = Image.new("L", (high * fine, high * fine))
    pen = ImageDraw.Draw(image)
    for points in SIGNS[text]:
        points = [(line / 2 + x * (high - line), line / 2 + y * (high - line)) for x, y in points]
        # open ends reach the edge of the box
        for i, j in ((0, 1), (-1, -2)):
            (x, y), (next_x, next_y) = points[i], points[j]
            if x == next_x and points[0] != points[-1]:
                points[i] = x, y + math.copysign(line / 2, y - next_y)
            elif y == next_y and text in "2357" and x in (line / 2, high - line / 2):
                points[i] = x + math.copysign(line / 2, x - next_x), y
        path = [(x * fine, y * fine) for x, y in softened(points, line * 0.75)]
        pen.line(path, fill=255, width=round(line * fine), joint="curve")
    return image.resize((image.width // 2, image.height // 2), Image.Resampling.BOX)


class Canvas:
    def __init__(self):
        self.ink = np.zeros((SIZE[1] * FINE, SIZE[0] * FINE, 3), np.float32)

    # x is the centre and base the line it stands on, on whole pixels to stay sharp
    def text(self, text, x, base, high, color):
        image = np.asarray(sign(text, high), np.float32)[..., None] / 255
        top, left = (round(base) - high) * FINE, round(x - high / 2) * FINE
        part = self.ink[top:top + image.shape[0], left:left + image.shape[1]]
        part[:] = part * (1 - image) + np.array(color, np.float32) * image

    def picture(self):
        return self.ink.reshape(SIZE[1], FINE, SIZE[0], FINE, 3).mean(axis=(1, 3))


def numbers(canvas):
    for rpm in range(0, TOP_RPM + 1, 2000):
        x, y, in_x, _ = place(at(rpm))
        x, y = (x + 7, y + 21) if rpm == 0 else (x + in_x * 10 + 2 if rpm == 2000 else x, TOP + 22)
        canvas.text(str(rpm // 1000), x, y, NUMBER_HIGH, WHITE)


# the parts of the bar: for each one its samples, and how far along the bar they are
@functools.lru_cache(None)
def parts():
    along, under = grid()
    whole = (along >= 0) & (along <= END) & (under >= 0)
    lines, cells = whole & (under < 2), np.zeros_like(whole)
    for step in range(0, TOP_RPM + 1, 1000):
        near = np.abs(along - tick(step))
        lines |= (near < 1) & whole & (under < (5 if step % 2000 else 7))
        if 0 < step < TOP_RPM:
            cells |= near < 2
    masks = whole & (under >= 3) & (under < 10) & ~cells, whole & (under >= 3) & (under < 5), lines
    return [(np.flatnonzero(mask), along[mask]) for mask in masks]


# white, yellow when it is nearly time to shift, all red when it is
def bar(rpm):
    canvas = Canvas()
    (body, far), (stripe, off), (lines, _) = parts()
    full, ready, shift = at(min(rpm, TOP_RPM)), at(READY_RPM), at(SHIFT_RPM)
    main, late = (WHITE, YELLOW) if rpm < SHIFT_RPM else (RED, RED)
    ink = canvas.ink.reshape(-1, 3)
    ink[stripe[(off > full) & (off >= ready) & (off < shift)]] = YELLOW
    ink[stripe[(off > full) & (off >= shift)]] = RED
    ink[body[far <= full]] = main
    ink[body[(far <= full) & (far >= ready)]] = late
    ink[lines] = WHITE
    numbers(canvas)
    return canvas.picture()
