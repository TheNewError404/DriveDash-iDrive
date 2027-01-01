# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# builds what the installer puts on the head unit: the page's library, its description and images, and its programs;
# the page is made twice, for metric and for US units
import argparse
import json
from pathlib import Path
import shutil
import sys
import tempfile
import xml.etree.ElementTree as ET
from zipfile import ZipFile, ZIP_DEFLATED

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
OUT = ROOT / "build/my-dashboard"
sys.path[:0] = [str(HERE / "panel"), str(HERE / "hud"), str(ROOT / "tools/build")]
from both import told
from ids import US
from layout import Panel
import letters
import tables
from toolchain import Toolchain

NAME = "MyDashboard"
TITLE = "DriveDash"
VERSION = json.loads((ROOT / "package.json").read_text(encoding="utf-8"))["version"]
TEXTS = (TITLE, TITLE, f"{TITLE} settings", "Keep reading behind other pages", "Chrono", "Best runs",
         "Clear the best runs of Chrono",
         f"{TITLE} {VERSION} by Luca - TheNewError404", "github.com/TheNewError404/DriveDash-iDrive",
         "Head-up display", "Record the drives for the PC",
         "Track mode: faster readings at full load")
LANGUAGES = "de", "en-UK", "en-US", "es-ES", "es-US", "fr-CA", "fr-FR", "it", "pt", "pl", "ru"
PAGE = [HERE / "page/entry.cpp", *sorted((ROOT / "platform/hmi-page").glob("*.cpp"))]
LINK = sorted((ROOT / "platform/car-link").glob("*.cpp"))
PROGRAMS = {
    "nbt_dash": [*(HERE / f"reader/{part}.cpp" for part in ("main", "session", "replies", "values", "tunnel")), *LINK],
    "nbt_hud_solo": [*sorted((HERE / "hud").glob("*.cpp")), *LINK],
}
# beyond these iDrive has dropped a page or a part of it, without a word
MOST_DESCRIPTION, MOST_IMAGES = 100_000, 900_000
MOST_OF_A_KIND, MOST_DRAWN = 240, 60


def check_limits(description, archive):
    app = ET.fromstring(description)
    drawn = max(len(state.findall("components/image")) for state in app.findall(".//hmiStates/*"))
    counts = {
        "bytes in the description": (len(description), MOST_DESCRIPTION - 1),
        "bytes in the images": (archive.stat().st_size, MOST_IMAGES - 1),
        "images on one page": (drawn, MOST_DRAWN),
        "components": (sum(map(len, app.iter("components"))), MOST_OF_A_KIND),
        "models": (sum(node.tag.endswith("Model") for node in app.iter()), MOST_OF_A_KIND),
    }
    for name, (count, most) in counts.items():
        print(f"{count:,} {name}, at most {most:,}")
        if count > most:
            raise SystemExit(f"too many {name}")


def draw(stage):
    description, archive = stage / f"{NAME}.xml", stage / f"{NAME}_ALL_Images.zip"
    with ZipFile(archive, "w", ZIP_DEFLATED) as images:
        for number, png in Panel().generate(description):
            images.writestr(f"{number}.png", png)
    check_limits(description.read_bytes(), archive)
    with ZipFile(stage / f"{NAME}_ALL_Texts.zip", "w", ZIP_DEFLATED) as texts:
        lines = "".join(f"{number}={text}\n" for number, text in enumerate(TEXTS, 1))
        for language in LANGUAGES:
            texts.writestr(f"{language}.txt", f"100000={language}\n{lines}")


def compile_all(tools, stage, idrive):
    (OUT / f"letters{'-us' * US}.inc").write_text(letters.header(), encoding="ascii", newline="\n")
    library = stage / f"lib{NAME}.so"
    needed = tools.library(library, PAGE, idrive, *["-DDASH_US"] * US)
    (stage / "symbols.txt").write_text(tools.symbols(library, needed), encoding="ascii")
    # the programs know no units
    if US:
        return
    (OUT / "hud_tables.inc").write_text(tables.header(), encoding="ascii", newline="\n")
    for name, sources in PROGRAMS.items():
        tools.program(stage / name, sources)


def finish(stage, payload):
    shutil.rmtree(payload, ignore_errors=True)
    payload.mkdir()
    for path in stage.iterdir():
        shutil.move(path, payload)
    print(payload)


def main():
    options = argparse.ArgumentParser(description="makes everything that goes on the head unit")
    options.add_argument("--fw", type=Path, default=ROOT / "local/hmi-libs",
                         help="where the two iDrive libraries of your own head unit are")
    idrive = options.parse_args().fw.resolve()
    if not told():
        return
    folder = OUT / ("page-us" if US else "page")
    folder.mkdir(parents=True, exist_ok=True)
    # nothing of an earlier build goes before the new one is complete
    with tempfile.TemporaryDirectory() as temp:
        stage = Path(temp) / "stage"
        stage.mkdir()
        compile_all(Toolchain(temp), stage, idrive)
        draw(stage)
        shutil.copy(HERE / f"page/{NAME}.manifest", stage)
        finish(stage, folder / "payload")


if __name__ == "__main__":
    main()
