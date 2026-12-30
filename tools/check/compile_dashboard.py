# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# compile the dashboard's own translation units with every warning as an error (compile only, nothing is run)
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools/build"))
from toolchain import Toolchain

APP = ROOT / "apps/my-dashboard"
SOURCES = [*sorted((APP / "reader").glob("*.cpp")), APP / "page/entry.cpp", *sorted((APP / "hud").glob("*.cpp")),
           *sorted((ROOT / "platform/hmi-page").glob("*.cpp")), *sorted((ROOT / "platform/car-link").glob("*.cpp"))]


def compiles(tools, source):
    try:
        tools.check(source)
    except subprocess.CalledProcessError:
        return False
    return True


with tempfile.TemporaryDirectory() as temp:
    tools = Toolchain(temp)
    with ThreadPoolExecutor(3) as pool:
        results = list(pool.map(lambda source: compiles(tools, source), SOURCES))
for source, ok in zip(SOURCES, results):
    print(source.relative_to(ROOT).as_posix(), "ok" if ok else "FAILED")
sys.exit(not all(results))
