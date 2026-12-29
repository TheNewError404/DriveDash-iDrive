# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# the page's description for iDrive: which image stands where, on the whole page and beside split screen
from dataclasses import dataclass
import xml.etree.ElementTree as ET

BESIDE = 690   # the pixels that split screen leaves of a page
AWAY = 2000    # a place right of the screen, for what is not shown
ACROSS, DOWN = 20, 21  # the properties that iDrive reads a place from
FIXED = {1: "true", 2: "false", 3: "true", 39: 0}  # the same for every image

# the message of the first start, whose texts the page fills in; page and description share these numbers
NOTICE_MODELS = 6, 7, 8, 9, 14
NOTICE = {
    "models": "".join(f'<raDataModel id="{model}"/>' for model in NOTICE_MODELS),
    "actions": '<raAction id="13"/>',
    "events": '<popupEvent id="12" priority="3" target="11"/>',
    "hmiStates": '<popupHmiState id="11" textModel="9"><components>' + "".join(
        f'<label id="{16 + line}" model="{6 + line}"><properties><property id="2" value="false"/></properties></label>'
        for line in range(3)) + '<button id="15" action="13" model="14"/></components></popupHmiState>',
}


@dataclass
class Spot:
    image: int
    size: tuple
    full: tuple = None
    beside: tuple = None


# a property with one value, or with another one for as long as split screen is on
def switched(properties, key, full, beside):
    node = ET.SubElement(properties, "property", id=str(key), value=str(full))
    if beside != full:
        choice = ET.SubElement(ET.SubElement(node, "condition", conditionType="LAYOUTBAG"), "assignments")
        for state, value in (("0", full), ("1", beside), ("2", full)):
            ET.SubElement(choice, "assignment", conditionValue=state, value=str(value))


def image_widget(parent, model, spot):
    node = ET.SubElement(parent, "image", id=str(100 + model), model=str(model))
    properties = ET.SubElement(node, "properties")
    for key, value in {**FIXED, 9: spot.size[0], 10: spot.size[1]}.items():
        ET.SubElement(properties, "property", id=str(key), value=str(value))
    # what is away in one layout keeps its height there
    full = spot.full or (AWAY, spot.beside[1])
    beside = spot.beside or (AWAY, spot.full[1])
    switched(properties, ACROSS, full[0], beside[0])
    switched(properties, DOWN, full[1], beside[1])


class Page:
    def __init__(self, template, size, corner):
        self.tree = ET.parse(template)
        self.size, self.corner = size, corner
        self.images, self.spots = {}, {}

    def add(self, first, images):
        for number, image in enumerate(images, first):
            if number in self.images:
                raise ValueError(f"two images have the number {number}")
            self.images[number] = image

    def inside(self, spot, x, y, width):
        room = width - spot.size[0], self.size[1] - spot.size[1]
        if not (0 <= x <= room[0] and 0 <= y <= room[1]):
            raise ValueError(f"image {spot.image} does not fit at {x}, {y}")
        return x + self.corner[0], y + self.corner[1]

    # x and y count from the panel's corner
    def place(self, model, image, x, y):
        if model in self.spots:
            raise ValueError(f"model {model} has a place already")
        spot = Spot(image, self.images[image].size)
        spot.full = self.inside(spot, x, y, self.size[0])
        self.spots[model] = spot
        ET.SubElement(self.tree.find(".//models"), "imageIdModel", id=str(model), imageId=str(image))

    # keeps the models beside split screen, so many pixels further right
    def keep_beside(self, models, shift=0):
        for spot in map(self.spots.get, models):
            x, y = (spot.full[i] - self.corner[i] for i in (0, 1))
            spot.beside = self.inside(spot, x + shift, y, BESIDE)

    def draw_widgets(self):
        components = self.tree.find(".//components")
        for model, spot in self.spots.items():
            image_widget(components, model, spot)

    # the finished description; iDrive loses the last state of one that does not end with a newline
    def description(self):
        app = self.tree.getroot().find("pluginApp")
        used = [node.get("id") for node in app.iter() if node.tag != "property" and node.get("id")]
        for part, xml in NOTICE.items():
            app.find(part).extend(ET.fromstring(f"<part>{xml}</part>"))
        added = [node.get("id") for node in app.iter() if node.tag != "property" and node.get("id")]
        if len(set(added)) != len(set(used)) + len(added) - len(used):
            raise ValueError("the first start notice takes a number that the page uses")
        text = ET.tostring(self.tree.getroot(), encoding="unicode").rstrip().replace(" />", "/>")
        return f'<?xml version="1.0" encoding="UTF-8"?>\n{text}\n'.encode()
