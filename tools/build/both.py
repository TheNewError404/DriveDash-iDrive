# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# runs a script once for the metric units and once for the US ones, both at the same time
import os
import subprocess
import sys

UNITS = "metric", "us"


# whether this run is for one of them already; otherwise both are done when this returns
def told():
    if "DASH_UNITS" in os.environ:
        return True
    runs = [subprocess.Popen([sys.executable, "-B", *sys.argv], env={**os.environ, "DASH_UNITS": units})
            for units in UNITS]
    if any([run.wait() for run in runs]):
        raise SystemExit(1)
    return False
