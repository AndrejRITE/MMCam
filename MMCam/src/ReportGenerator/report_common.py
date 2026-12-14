"""Shared entry point for the report plot scripts.

MMCam writes one JSON parameter file (*.txt) per plot and starts a script with
one or more of those files as arguments. Each script only provides a function
that draws one plot from the parsed parameters.

- Files are read as UTF-8, so non-ASCII paths (e.g. Czech folder names) work
  regardless of the Windows code page.
- Matplotlib runs headless (Agg), so no GUI toolkit is needed or opened.
- Every figure is closed after saving, so many plots in one process do not
  pile up in memory.
- Errors go to stderr with the failing file name and the exit code is 1, so
  MMCam can show the user what went wrong.
"""

import json
import os
import sys
import traceback

import matplotlib

matplotlib.use("Agg")

import matplotlib.pyplot as plt  # noqa: E402  (after matplotlib.use)
import numpy as np  # noqa: E402


def mm_ticks(size_px, pixel_size_um, count=5):
    """Tick positions in pixels and their labels in millimetres."""
    size_px = max(int(size_px), 1)
    positions = np.linspace(0, size_px - 1, min(count, size_px))
    labels = [f"{p * pixel_size_um / 1000.0:.2f}" for p in positions]
    return positions, labels


def run(draw):
    """Call draw(params) for every parameter file given on the command line."""
    files = [os.fsdecode(a) for a in sys.argv[1:]]
    if not files:
        print("No parameter file given.", file=sys.stderr)
        return 2

    failed = 0
    for data_file in files:
        try:
            with open(data_file, "r", encoding="utf-8") as f:
                params = json.load(f)
            out_path = os.fsdecode(params["filePath"])
            draw(params)
            plt.savefig(out_path, dpi=300)
            print(f"{os.path.basename(out_path)} created")
        except Exception as exc:  # report and continue with the next file
            failed += 1
            print(f"Failed to create a plot from '{data_file}': {exc}", file=sys.stderr)
            traceback.print_exc(file=sys.stderr)
        finally:
            plt.close("all")

    return 1 if failed else 0
