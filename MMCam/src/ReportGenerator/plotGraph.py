"""Two curves against the focus position (FWHM or gain). Arguments: one or more JSON parameter files."""

import sys

import numpy as np
import matplotlib.pyplot as plt

from report_common import run


def draw(params):
    first = np.array(params["firstData"], dtype=np.double)
    second = np.array(params["secondData"], dtype=np.double)
    size = int(params["dataSize"])
    start = float(params["startX"])
    step = float(params["step"])
    best = int(params["bestInGain"])

    x = start + np.arange(size) * step

    plt.figure()
    plt.plot(x, first, color=params["firstColor"], label=params["firstSmallLabel"], marker="o", markersize=3)
    plt.plot(x, second, color=params["secondColor"], label=params["secondSmallLabel"], marker="o", markersize=3)

    if 0 <= best < size:
        plt.axvline(x=x[best], color="red", linestyle="--", linewidth=2, label="Best Focus")

    plt.xlabel(params["xLabel"], fontsize=12)
    plt.ylabel(params["yLabel"], fontsize=12)
    plt.legend()


if __name__ == "__main__":
    sys.exit(run(draw))
