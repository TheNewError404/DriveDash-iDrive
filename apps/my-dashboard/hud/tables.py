# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# the fixed parts of the head-up display, ready for the head unit: the bar at each engine speed, gears and letters
import functools
import os
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageFont

from gauge import FINE, GEAR_BASE, GEAR_HIGH, GEAR_X, SHIFT_RPM, SIZE, Canvas, bar

FONT = Path(os.environ.get("WINDIR", "C:/Windows")) / "Fonts/bahnschrift.ttf"
STEP, LAST = 50, 160             # rpm for one step of the bar, and its last step
MAX_BYTES = 9424                 # the largest picture a cluster was seen to accept
GEARS = "–12345678NRP"
STREET = [chr(c) for c in (*range(32, 127), *range(0xA1, 0x180))] + list("–’“”…")
# name, height, weight and characters: roads and units, the distance, the road number
FONTS = (("small", 9, 500, STREET), ("large", 18, 600, list("0123456789,–")),
         ("plate", 7, 600, list("0123456789AESPR")))


# five bits a colour; nearly black becomes transparent, as black cannot be seen on the windscreen
def to_car(rgb):
    five = np.clip(np.round(rgb / 255 * 31), 0, 31).astype(np.uint16)
    pixels = 0x8000 | five[..., 0] << 10 | five[..., 1] << 5 | five[..., 2]
    return np.where(rgb.sum(axis=2) < 24, 0, pixels).astype(np.uint16)


# few pixels change from one step to the next: only those are kept, and the red bar starts from nothing again
def bars():
    first, places, inks, before = [], [], [], np.zeros((SIZE[1], SIZE[0]), np.uint16)
    for k in range(LAST + 1):
        now = to_car(bar(k * STEP))
        if k == SHIFT_RPM // STEP:
            before = np.zeros_like(now)
        first.append(len(places))
        where = np.flatnonzero(now != before)
        places += where.tolist()
        inks += now.ravel()[where].tolist()
        before = now
    return [*first, len(places)], places, inks


def gears():
    top, left = GEAR_BASE - GEAR_HIGH, round(GEAR_X - GEAR_HIGH / 2)
    out = []
    for sign in GEARS:
        canvas = Canvas()
        canvas.text(sign, GEAR_X, GEAR_BASE, GEAR_HIGH, (255, 255, 255))
        whole = np.round(canvas.picture()[..., 0]).astype(int)
        part = whole[top:top + GEAR_HIGH, left:left + GEAR_HIGH]
        assert part.sum() == whole.sum(), sign
        out += part.ravel().tolist()
    return top, left, out


# the font at the size that makes a capital letter this high
@functools.lru_cache(None)
def lettering(high, weight, width=88, fine=16):
    axes = [weight, width]
    font = ImageFont.truetype(str(FONT), 1000)
    font.set_variation_by_axes(axes)
    top, bottom = font.getbbox("H")[1::2]
    size = round(1000 * high * fine / (bottom - top))
    font = ImageFont.truetype(str(FONT), round(size * FINE / fine))
    font.set_variation_by_axes(axes)
    return font


# one bit for each sample, six by six samples for a pixel
def glyphs():
    bits, letters, fonts = [], [], []
    for _, high, weight, chars in FONTS:
        font = lettering(high, weight)
        fonts.append((len(letters), len(chars)))
        for char in sorted(chars):
            image = Image.new("L", (high * FINE * 3, high * FINE * 3))
            origin = high * FINE, high * FINE * 2
            ImageDraw.Draw(image).text(origin, char, 255, font=font, anchor="ls")
            mask = np.asarray(image) >= 128
            rows, columns = np.flatnonzero(mask.any(1)), np.flatnonzero(mask.any(0))
            advance = round(font.getlength(char))
            if not rows.size:
                letters.append((ord(char), 0, 0, 0, 0, advance, len(bits)))
                continue
            part = mask[rows[0]:rows[-1] + 1, columns[0]:columns[-1] + 1]
            left, top = int(columns[0]) - origin[0], int(rows[0]) - origin[1]
            letters.append((ord(char), left, top, part.shape[1], part.shape[0], advance, len(bits)))
            bits += np.packbits(part, axis=1, bitorder="little").ravel().tolist()
    return bits, letters, fonts


def table(kind, name, values, wide=24):
    rows = ",\n".join("    " + ", ".join(map(str, values[i:i + wide])) for i in range(0, len(values), wide))
    return f"static const {kind} {name}[] = {{\n{rows}}};"


def header():
    first, places, inks = bars()
    top, left, masks = gears()
    bits, letters, fonts = glyphs()
    return "\n".join((
        "// written by tables.py during the build",
        f"enum {{ last_step = {LAST}, revs_per_step = {STEP}, shift_step = {SHIFT_RPM // STEP}, "
        f"most_bytes = {MAX_BYTES} }};",
        f"enum {{ gear_top = {top}, gear_left = {left}, gear_side = {GEAR_HIGH} }};",
        "enum Font { " + ", ".join(name for name, *_ in FONTS) + " };",
        "struct Glyph { unsigned short code; short left, high, width, height, advance; unsigned place; };",
        "struct Series { int first, count; };",
        table("unsigned short", "bar_first", first), table("unsigned short", "bar_places", places),
        table("unsigned short", "bar_inks", inks),
        f"static const char gear_signs[] = \"-{GEARS[1:]}\";", table("unsigned char", "gears", masks, 33),
        "static const Series fonts[] = {" + ", ".join(f"{{{a}, {b}}}" for a, b in fonts) + "};",
        table("Glyph", "glyphs", ["{" + ", ".join(map(str, one)) + "}" for one in letters], 6),
        table("unsigned char", "glyph_bits", bits, 40), ""))
