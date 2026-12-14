"""2D colour-map image of a cropped spot. Arguments: one or more JSON parameter files."""

import sys

import numpy as np
import matplotlib.pyplot as plt

from report_common import mm_ticks, run


def draw(params):
    width = int(params["width"])
    height = int(params["height"])
    pixel_size = float(params["pixelSizeUM"])
    array = np.array(params["data"], dtype=np.uint16).reshape((height, width))

    plt.figure()
    plt.imshow(array, cmap=params["colormap"])
    plt.xlabel("Distance [mm]", fontsize=12)
    plt.ylabel("Distance [mm]", fontsize=12)
    plt.xticks(*mm_ticks(width, pixel_size))
    plt.yticks(*mm_ticks(height, pixel_size))


if __name__ == "__main__":
    sys.exit(run(draw))
