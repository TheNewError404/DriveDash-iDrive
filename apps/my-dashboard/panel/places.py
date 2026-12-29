# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# reads the places back from a built description, for the test of the panel
from page_xml import ACROSS, AWAY, BESIDE, DOWN


# the value of each layout: the whole page, split screen, and the whole page again
def values(widget, key):
    node = widget.find(f"properties/property[@id='{key}']")
    given = [int(item.get("value")) for item in sorted(node.iter("assignment"), key=lambda i: i.get("conditionValue"))]
    always = int(node.get("value"))
    assert not given or len(given) == 3 and given[0] == given[2] == always
    return given[:2] or [always, always]


# checks that every image has its own size and a place on the panel; returns the models that split screen keeps
def kept_beside(state, models, images, size, corner):
    widgets = {int(widget.get("model")): widget for widget in state.findall(".//image")}
    assert widgets.keys() == models.keys()
    kept = set()
    for model, widget in widgets.items():
        width, height = images[models[model]].size
        assert values(widget, 9) == [width] * 2 and values(widget, 10) == [height] * 2, model
        across, down = values(widget, ACROSS), values(widget, DOWN)
        assert across != [AWAY, AWAY], model
        for x, y, room in zip(across, down, (size[0], BESIDE)):
            assert corner[1] <= y <= corner[1] + size[1] - height, model
            assert x == AWAY or corner[0] <= x <= corner[0] + room - width, model
        if across[1] != AWAY:
            kept.add(model)
    return kept
