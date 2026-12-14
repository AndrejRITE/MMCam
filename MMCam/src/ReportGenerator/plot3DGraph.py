"""3D surface of a cropped spot. Arguments: one or more JSON parameter files."""

import sys

import numpy as np
import matplotlib.pyplot as plt

from report_common import mm_ticks, run


def draw(params):
    width = int(params["width"])
    height = int(params["height"])
    pixel_size = float(params["pixelSizeUM"])
    data = np.array(params["data"], dtype=np.uint16).reshape((height, width))

    x, y = np.meshgrid(np.arange(width), np.arange(height))

    fig = plt.figure(figsize=(10, 8))
    ax = fig.add_subplot(111, projection="3d")
    ax.plot_surface(x, y, data, cmap=params["colormap"])

    ax.set_xlabel("Distance [mm]")
    ax.set_ylabel("Distance [mm]")
    ax.set_zlabel("Intensity [a.u.]")

    xt, xl = mm_ticks(width, pixel_size)
    yt, yl = mm_ticks(height, pixel_size)
    ax.set_xticks(xt)
    ax.set_xticklabels(xl)
    ax.set_yticks(yt)
    ax.set_yticklabels(yl)


if __name__ == "__main__":
    sys.exit(run(draw))
