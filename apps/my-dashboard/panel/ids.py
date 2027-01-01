# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# the ids and gauge ranges that page/ids.hpp defines, read so the images cannot drift from the page; DASH_UNITS in the
# environment says for which units, metric or us
import os
from pathlib import Path
import re
from types import SimpleNamespace

PAGE = Path(__file__).resolve().parents[1] / "page"
UNITS = os.environ.get("DASH_UNITS", "metric")
US = UNITS == "us"


def load():
    text = "".join((PAGE / f"{name}.hpp").read_text(encoding="utf-8") for name in ("ids", f"ids_{UNITS}"))
    pairs = re.findall(r"\b([a-z][a-z0-9_]*) = (\d+)\b", text)
    return SimpleNamespace(**{name: int(value) for name, value in pairs})


IDS = load()
