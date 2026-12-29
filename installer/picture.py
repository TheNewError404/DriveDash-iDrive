# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# draws the picture of the installer's window: the dashboard under full load, seen from the front on the car's screen
from pathlib import Path
import sys

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent / "apps/my-dashboard/panel"))

import preview  # it knows the way to the other folders
from PIL import Image, ImageDraw
from ink import Sheet
from scenes import SCENES
from theme import HEIGHT, PANEL_WIDTH, SCREEN

FINE = 4
# third gear, close to the shift lights, everything warm and in the white
VALUES = {**SCENES["shift"], "rpm": 5400, "speed": 97, "gear": 6, "torque": 404, "boost": 920, "boost_target": 950,
          "wastegate": 18, "oil": 104, "oil_pressure": 4700, "coolant": 97, "gearbox": 91, "iat": 36, "exhaust": 748,
          "rail": 189, "rail_target": 190, "advance": 135, "retard": (0, 0, 0, 0, 0, 0), "slope": 2, "volts": 141}
SIZE = 1140, 510
# the frame from the outside in: its inset, the radius of its corners and its colour
FRAME = (0, 16, "#2b333e"), (2, 14, "#0c0f14"), (16, 4, "#000000")


def frame():
    image = Image.new("RGBA", (SIZE[0] * FINE, SIZE[1] * FINE), (0, 0, 0, 0))
    draw = ImageDraw.Draw(image)
    for inset, radius, ink in FRAME:
        box = [v * FINE for v in (inset, inset, SIZE[0] - inset, SIZE[1] - inset)]
        draw.rounded_rectangle((box[0], box[1], box[2] - 1, box[3] - 1), radius * FINE, fill=ink)
    return image.resize(SIZE, Image.Resampling.LANCZOS)


def picture():
    panel, pngs = preview.build()
    dark = Image.new("RGBA", (1280, 480), "#000000")
    shot = preview.picture(panel, pngs, dark, VALUES).crop(
        (SCREEN[0], SCREEN[1], SCREEN[0] + PANEL_WIDTH, SCREEN[1] + HEIGHT))
    image = frame()
    left = (SIZE[0] - PANEL_WIDTH) // 2
    image.paste(shot, (left, SIZE[1] - HEIGHT - 36))
    name = Sheet(*SIZE)
    name.text(left, 58, "DriveDash", 30, "#c9d2dc", spacing=1)
    image.alpha_composite(name.image)
    return image


if __name__ == "__main__":
    picture().save(HERE / "window/dashboard.webp", lossless=True, method=6)
