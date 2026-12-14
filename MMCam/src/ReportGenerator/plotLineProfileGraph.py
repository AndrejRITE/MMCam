"""Line profile through the spot centre. Arguments: one or more JSON parameter files."""

import sys

import numpy as np
import matplotlib.pyplot as plt

from report_common import run


def draw(params):
    profile = np.array(params["lineProfileData"], dtype=np.double)
    axis = np.array(params["horizontalAxisData"], dtype=np.double)

    plt.figure()
    plt.plot(axis, profile, color=params["lineColour"])
    plt.title(params["title"])
    plt.xlabel(params["xLabel"], fontsize=12)
    plt.ylabel(params["yLabel"], fontsize=12)


if __name__ == "__main__":
    sys.exit(run(draw))
