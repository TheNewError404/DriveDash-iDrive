# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# check the built description and images against the page's ids and its drawing rules
import io
import json
from pathlib import Path
import re
import sys
import xml.etree.ElementTree as ET
from zipfile import ZipFile

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
sys.path[:0] = [str(HERE), str(ROOT / "tools/build")]

from PIL import Image

from both import told
from ids import IDS, UNITS, US
from places import kept_beside
import rules
from theme import HEIGHT, ORIGIN, PANEL_WIDTH

BUILD = ROOT / "build/my-dashboard" / ("page-us" if US else "page") / "payload"


# the image that each model shows before the page changes it; two parts of the description may not share a number
def first_images(tree):
    seen, first = set(), {}
    for part in tree.iter():
        number = part.get("id")
        if number is None or part.tag == "property":
            continue
        assert number not in seen, f"{number} is used twice"
        seen.add(number)
        if part.tag == "imageIdModel":
            first[int(number)] = int(part.get("imageId"))
    return first


def check_layout(payload, images):
    tree = ET.parse(payload / "MyDashboard.xml")
    models = first_images(tree)
    assert (models.pop(30), models.pop(IDS.chrono_icon)) == (56892, IDS.img_stopwatch)
    assert models.pop(IDS.chrono_notice) == IDS.img_notice + IDS.notice_none
    assert models == rules.empty()
    state, chrono, *_ = tree.findall(".//toolbarHmiState")
    shown = [int(widget.get("model")) for widget in state.findall("components/image")]
    # it is unknown whether the buttons count among the 60 images that iDrive draws
    assert len(shown) == IDS.model_end - IDS.model_first <= 59
    assert shown[:2] == [IDS.model_back, IDS.model_side_back] and shown[-1] == IDS.model_status
    # the flag and the stopwatch
    assert [b.get("action") for b in state.findall("toolbarComponents/button")] == ["22", "51"]
    check_settings(tree, state)
    check_chrono(tree, state, chrono, images)
    beside = kept_beside(state, models, images, (PANEL_WIDTH, HEIGHT), ORIGIN)
    assert {IDS.model_back, IDS.model_rpm, IDS.model_oil, IDS.model_boost, IDS.model_track, IDS.model_status} <= beside
    assert not beside & {IDS.model_side_back, IDS.model_rpm_bar, IDS.model_speed, IDS.model_afr, IDS.model_bars}


# OPTION shows the project's address and the settings, a page of its own with five boxes
def check_settings(tree, state):
    switches = "background", "hud_switch", "drive_switch", "track_switch"
    headers = [(HERE.parent / f"page/{name}.hpp").read_text(encoding="utf-8") for name in switches]
    own = [tuple(re.search(rf"\b{kind} = (\d+)", text)[1] for kind in ("action", "model")) for text in headers]
    menus = tree.findall(".//optionComponents")
    assert len(menus) == len(tree.findall(".//toolbarHmiState"))
    for menu in menus:
        assert [(b.get("model"), b.get("action")) for b in menu] == [("94", "25"), ("26", "25")]
    target = tree.find(".//hmiAction[@id='25']").get("target")
    assert target == str(IDS.settings_state)
    settings = tree.find(f".//hmiState[@id='{target}']")
    assert settings.get("parentId") == state.get("id")
    boxes = [(box.get("action"), box.get("model")) for box in settings.findall("components/checkbox")]
    assert boxes == [*own, (str(IDS.chrono_clear_action), str(IDS.chrono_clear_model))]
    for action, model in boxes:
        assert tree.find(f".//raAction[@id='{action}']") is not None
        assert tree.find(f".//raBoolModel[@id='{model}']") is not None
    check_about(tree, settings)


# under the boxes: the version with the author, and where the project is
def check_about(tree, settings):
    with ZipFile(BUILD / "MyDashboard_ALL_Texts.zip") as packed:
        texts = [dict(line.split("=", 1) for line in packed.read(name).decode().splitlines())
                 for name in packed.namelist()]
    version = json.loads((ROOT / "package.json").read_text(encoding="utf-8"))["version"]
    numbers = [tree.find(f".//textIdModel[@id='{label.get('model')}']").get("textId")
               for label in settings.findall("components/label")]
    for text in texts:
        about, place = (text[number] for number in numbers)
        assert version in about and "TheNewError404" in about and place.startswith("github.com/")


# three pictures side by side fill the page, with the notice over them
def check_pictures(state, picture, notice):
    widgets = state.findall("components/image")
    assert [int(w.get("model")) for w in widgets] == [*(picture + i for i in range(3)), notice]
    left = 0
    for widget in widgets[:3]:
        size = {p.get("id"): p.get("value") for p in widget.iter("property")}
        assert (int(size["20"]) - ORIGIN[0], int(size["21"]) - ORIGIN[1], int(size["10"])) == (left, 0, HEIGHT)
        left += int(size["9"])
    assert left == PANEL_WIDTH


# the stopwatch button opens a page with three pictures side by side and a notice over them
def check_chrono(tree, state, chrono, images):
    assert (chrono.get("id"), chrono.get("parentId")) == (str(IDS.chrono_state), state.get("id"))
    assert tree.find(".//hmiAction[@id='51']").get("target") == chrono.get("id")
    assert chrono.get("textModel") == str(IDS.chrono_title)
    flag, = chrono.findall("toolbarComponents/button")
    assert flag.get("action") == str(IDS.chrono_best_action)
    assert tree.find(f".//raAction[@id='{IDS.chrono_best_action}']") is not None
    made = [int(m.get("id")) for m in tree.findall(".//raImageModel")]
    assert made == [IDS.chrono_picture + i for i in range(3)]
    check_pictures(chrono, IDS.chrono_picture, IDS.chrono_notice)
    assert {images[IDS.img_notice + i].size for i in range(3)} == {(520, 80)}
    assert images[IDS.img_notice + IDS.notice_none].getbbox() is None and images[IDS.img_stopwatch].getbbox()


# every value the page can be given, far past both ends, has an installed image
def check_selection(images):
    for i in range(-60, 260, 3):
        values = dict(rpm=max(i * 40, 0), speed=i * 4, gear=i % IDS.gear_glyphs, torque=i * 6, boost=i * 15,
                      oil=i, coolant=i, iat=i, oil_pressure=max(i * 55, 0), gearbox=i,
                      exhaust=i * 5, rail=max(i * 2, 0), throttle=None if i % 5 == 0 else i,
                      brake=None if i % 5 == 1 else i % 2 == 0,
                      boost_target=None if i % 7 == 0 else i * 14, afr=None if i % 7 == 1 else abs(i) * 2,
                      afr_target=None if i % 7 == 2 else abs(i), rail_target=None if i % 7 == 6 else i * 3,
                      wastegate=None if i % 7 == 0 else i, ron=None if i % 7 == 3 else i,
                      slope=None if i % 7 == 2 else i * 2,
                      advance=None if i % 7 == 5 else i * 5, volts=None if i % 7 == 6 else i,
                      retard=None if i % 7 == 4 else [c * abs(i) // 3 for c in range(6)],
                      maxima=i % 4 == 0, dme=i % 3, track=i % 3 == 0,
                      blink=i % 2 == 0, knock=(None, 1, 0, 2, 9, 10, 250)[i % 7],
                      alarm=None if i % 5 else abs(i) % IDS.alarm_kinds, red=i % 10 == 0)
        # the colours that the page gives only to values in their range
        if i >= 0:
            values |= dict(lean=i % 2 == 0, starved=0 <= i * 2 < 260, rail_low=0 <= i * 2 < IDS.rail_low_bar,
                           oil_low=i % 3 == 0,
                           flat_out=values["wastegate"] is not None and i <= IDS.wastegate_shut_pct)
        ids = rules.choose(values)
        assert set(ids) == set(range(IDS.model_first, IDS.model_end)), values
        assert set(ids.values()) <= set(images), values
        # a model keeps the size of its image, so whatever it shows must have that size
        assert all(images[image].size == images[first].size for (_, image), (_, first) in
                   zip(sorted(ids.items()), sorted(rules.empty().items()))), values


# number and picture of everything in the ZIP; reading a file from it checks its sum too
def unpack(path):
    with ZipFile(path) as packed:
        for name in packed.namelist():
            yield int(name.removesuffix(".png")), Image.open(io.BytesIO(packed.read(name))).convert("RGBA")


def main():
    images = dict(unpack(BUILD / "MyDashboard_ALL_Images.zip"))
    check_layout(BUILD, images)
    check_selection(images)
    print(len(images), "images fit the page,", UNITS)


if __name__ == "__main__" and told():
    main()
