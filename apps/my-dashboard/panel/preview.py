# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# pictures of the dashboard on the PC for example values, without a car or the QNX toolchain
import argparse
import io
from pathlib import Path
import sys
import tempfile

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
sys.path.insert(0, str(HERE))

from PIL import Image, ImageDraw

import chrono
from ink import Sheet
from layout import Panel
from page_xml import BESIDE
import rules
from scenes import SCENES
from theme import ORIGIN, SCREEN

OUT = ROOT / "build/my-dashboard"
IMAGES = ROOT / "docs/images"
DOCS = {"cruise": "my-dashboard", "attack": "full-load", "oil-pressure": "alarm"}


# the iDrive screen around the panel, with the name that iDrive writes in the header; under says whether the button
# of Chrono is there too
def frame(title="DriveDash", under=True):
    base = Image.open(ROOT / "docs/images/idrive-frame.png").convert("RGBA")
    name = Sheet(*base.size)
    name.text(80, 39, title, 34, "#aab2bd")
    base.alpha_composite(name.image)
    if under:
        ImageDraw.Draw(base).rounded_rectangle((6, 125, 71, 174), 4, "#10161f", "#2b3442", 1)
        base.alpha_composite(chrono.stopwatch(), (15, 126))
    return base


def picture(panel, pngs, back, values, split=False):
    screen = back.copy()
    if split:
        edge = SCREEN[0] + BESIDE
        screen.paste(screen.crop((edge, 0, 1280, 480)).point(lambda c: c // 3), (edge, 0))
    # the car reports the brake in every situation here
    ids = rules.choose({"brake": False, **values})
    # the order of the description: a later image covers an earlier one
    for model, spot in panel.spots.items():
        place = spot.beside if split else spot.full
        if place:
            x, y = place
            image = Image.open(io.BytesIO(pngs[ids[model]])).convert("RGBA")
            screen.alpha_composite(image, (SCREEN[0] + x - ORIGIN[0], SCREEN[1] + y - ORIGIN[1]))
    return screen.convert("RGB")


def build():
    panel = Panel()
    with tempfile.TemporaryDirectory() as temp:
        pngs = dict(panel.generate(Path(temp) / "MyDashboard.xml"))
    return panel, pngs


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("names", nargs="*", help="of: split, " + ", ".join(SCENES))
    parser.add_argument("--docs", action="store_true", help="also write the pictures of docs/images")
    args = parser.parse_args()
    panel, pngs = build()
    back = frame()
    out = OUT / "preview"
    out.mkdir(parents=True, exist_ok=True)
    for name in args.names or [*SCENES, "split"]:
        split = name == "split"
        picture(panel, pngs, back, SCENES["cruise" if split else name], split).save(out / f"{name}.png")
        print(out / f"{name}.png")
    if args.docs:
        for scene, name in DOCS.items():
            picture(panel, pngs, back, SCENES[scene]).save(IMAGES / f"{name}.png")
        print(IMAGES)


if __name__ == "__main__":
    main()
