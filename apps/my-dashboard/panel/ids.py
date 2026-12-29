# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# the ids and gauge ranges that page/ids.hpp defines, read so the images cannot drift from the page
from pathlib import Path
import re
from types import SimpleNamespace

HEADER = Path(__file__).resolve().parents[1] / "page/ids.hpp"


def load(header=HEADER):
    text = header.read_text(encoding="utf-8")
    pairs = re.findall(r"\b([a-z][a-z0-9_]*) = (\d+)\b", text)
    return SimpleNamespace(**{name: int(value) for name, value in pairs})


IDS = load()
