# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# draws the mark of DriveDash, a D with one slanted cut, as the program's icon and as the drawing in its window
import math
from pathlib import Path

from PIL import Image, ImageDraw

SIDE, FINE = 256, 8
WHITE, BLUE, GROUND = "#f4f6f8", "#1c69d4", "#070b12"
LEFT, TOP, BOTTOM, TURN, RADIUS = 58, 48, 208, 118, 80
FOOT, LEAN = 93.5, 76 / 176  # where the cut meets the bottom line, and how far it leans for each step up
GAP = 10
# side of the icon, share of the mark's own size, width of the cut: small ones get a larger mark and a wider cut
ICONS = (256, 1, GAP), (128, 1, GAP), (64, 1.06, 12), (48, 1.12, 13), (32, 1.2, 16), (24, 1.25, 20), (16, 1.32, 24)


# where a line with the lean of the cut, from this place on the bottom line, leaves the round side
def leave(foot):
    middle = (TOP + BOTTOM) / 2
    # x = foot + (BOTTOM - y) * LEAN put into the circle
    a = 1 + LEAN ** 2
    reach = foot + (BOTTOM - middle) * LEAN - TURN
    b = -2 * LEAN * reach
    y = (-b - math.sqrt(b * b - 4 * a * (reach ** 2 - RADIUS ** 2))) / (2 * a)
    return reach - LEAN * y + TURN, y + middle


# the two parts, each with its corners: a pair is a straight way there, a triple follows the round side
def parts(gap=GAP):
    first, second = leave(FOOT), leave(FOOT + gap)
    white = [(LEFT, TOP), (TURN, TOP), (*first, "round"), (FOOT, BOTTOM), (LEFT, BOTTOM)]
    blue = [second, (TURN, BOTTOM, "round"), (FOOT + gap, BOTTOM)]
    return white, blue


def path(corners):
    steps = [f"A{RADIUS} {RADIUS} 0 0 1 {c[0]:.2f} {c[1]:.2f}" if len(c) == 3 else f"L{c[0]:.2f} {c[1]:.2f}"
             for c in corners]
    return "M" + "".join(steps)[1:] + "Z"


def outline(corners):
    middle, points = (TOP + BOTTOM) / 2, []
    for corner in corners:
        if len(corner) == 3:
            start, end = (math.atan2(y - middle, x - TURN) for x, y in (points[-1], corner[:2]))
            points += [(TURN + RADIUS * math.cos(a), middle + RADIUS * math.sin(a))
                       for a in (start + (end - start) * i / 90 for i in range(91))]
        else:
            points.append(corner)
    return points


def icon(side, share, gap):
    scale = side * FINE / SIDE
    image = Image.new("RGBA", (side * FINE, side * FINE), (0, 0, 0, 0))
    draw = ImageDraw.Draw(image)
    draw.rounded_rectangle((0, 0, side * FINE - 1, side * FINE - 1), 52 * scale, fill=GROUND)
    for corners, ink in zip(parts(gap), (WHITE, BLUE)):
        draw.polygon([tuple((128 + (v - 128) * share) * scale for v in point) for point in outline(corners)], fill=ink)
    return image.resize((side, side), Image.Resampling.LANCZOS)


def drawing():
    white, blue = (path(corners) for corners in parts())
    return (f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="{LEFT} {TOP} {TURN + RADIUS - LEFT} {BOTTOM - TOP}">\n'
            f'<path fill="{WHITE}" d="{white}"/>\n<path fill="{BLUE}" d="{blue}"/>\n</svg>\n')


if __name__ == "__main__":
    window = Path(__file__).with_name("window")
    first, *others = [icon(*size) for size in ICONS]
    first.save(window / "icon.ico", sizes=[(side, side) for side, *_ in ICONS], append_images=others)
    (window / "mark.svg").write_text(drawing(), encoding="utf-8", newline="\n")
