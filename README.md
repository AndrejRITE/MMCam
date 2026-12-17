<div align="center">

<img src="MMCam/src/img/logo.ico" alt="MMCam logo" width="96">

# MMCam

**Camera control, live imaging and focal-spot analysis for X-ray optics and imaging experiments**

![Platform](https://img.shields.io/badge/platform-Windows%2010%2F11%20x64-0078D6)
![Language](https://img.shields.io/badge/C%2B%2B-20-00599C)
![GUI](https://img.shields.io/badge/GUI-wxWidgets-5C2D91)
![License](https://img.shields.io/badge/license-proprietary-lightgrey)

[Overview](#overview) •
[Features](#features) •
[Supported hardware](#supported-hardware) •
[Installation](#installation) •
[Building from source](#building-from-source) •
[Configuration](#configuration) •
[Documentation](#documentation)

</div>

---

## Overview

**MMCam** (*Motor Motion Camera*) is a Windows desktop application developed by
**Rigaku Innovative Technologies Europe s.r.o.** for acquiring, visualising and analysing
images from scientific cameras. It combines camera control, motorised stage control and
quantitative image analysis in one tool, and is used to align and focus X-ray optics,
run automated focus scans, characterise detectors and produce test reports.

![MMCam main window](MMCam/src/Help/img/main_app_window.png)

## Features

### Acquisition
- **Camera control** — sensor cooling, exposure, binning (averaging or summing), region of interest and gain.
- **Live view and single shots** — continuous capture with optional saving of every frame, or one-click 16-bit TIFF snapshots.
- **Camera telemetry** — sensor temperature and cooler power charted over time.
- **Post-processing** — background (dark) subtraction, flat-field correction, median filtering and image rotation / mirroring, applied in real time.

### Visualisation
- **Fast preview for very large sensors** (100 MP and more): only the visible pixels are rendered, so zoom, pan and level changes stay interactive.
- **Interactive histogram** with automatic or manual black/white levels and linear/log scaling.
- **Overlays** — image statistics (including clipped and saturated pixels), physical scale bar, minimap, FPS counter and ROI outline.
- Multiple colormaps (greyscale, inverted, jet, hot, cool, winter, copper, ImageJ 16 colours).

### Analysis
- **Robust focal-spot analysis** — FWHM, HEW (EE50), EE80, D4σ (ISO 11146), centroid, ellipticity, SNR and integrated signal, with hot-pixel rejection and saturation / low-signal warnings.
- **Line profiles** — averaged row and column profiles through a draggable crosshair.
- **Annuli** — ring-shaped regions for annular measurements (e.g. capillary optics).
- **Alignment meshes** — independent grid and concentric-circle overlays.
- One-key export of spot-analysis results as tab-separated text for Excel, Origin or notebooks.

### Measurements and automation
- **Focus scans** — step a motorised stage, capture at every position and locate the best focus automatically from a parabolic fit of the HEW.
- **Camera test** — unattended, resumable acquisition plans (exposure, temperature, gain, read mode, repeats) for detector characterisation. Runs are analysed automatically into an HTML report with read noise, offset, dark current, DSNU, row/column noise, hot/cold pixels and optional pass/fail limits.
- **Spectroscopy mode** — single-photon event counting with charge-sharing correction, accumulated into an energy (ADU) histogram.
- **PDF report generation** — test reports for X-ray optics built from focus and circle series, flat-field references and optional X-ray test images (Python + LaTeX).

## Supported hardware

| Category | Manufacturer | Notes |
|---|---|---|
| Cameras | **Moravian Instruments** | C1x series |
| | **Ximea** | via xiAPI |
| | **Tucsen** | via TUCam API |
| | **Advacam** | Timepix detectors via PIXet Pro (`pxcore`) |
| Motorised stages | **Standa** | 8SMC controllers via libximc (USB or Ethernet) |
| | **Xeryon** | piezo stages, driven through the bundled Python scripts |

> [!IMPORTANT]
> Only the devices listed above are supported. Up to nine motorised axes can be used at once,
> organised into three groups — **Detector**, **Optics** and **Aux** — each with X, Y and Z.

## Installation

1. Download the latest signed installer (`MMCam_x.y.z.exe`) from the
   [Releases](https://github.com/AndrejRITE/MMCam/releases) page.
2. Run the installer. It installs the application, the user guide, the report generator and the
   required Microsoft Visual C++ runtimes.
3. Install the drivers / SDKs of the cameras and stages you intend to use (see
   [Supported hardware](#supported-hardware)).
4. *Optional, for PDF reports:* install **Python 3.12+** (with the `py` launcher) and a LaTeX
   distribution (**MiKTeX** or **TeX Live**) available on the `PATH`. On first use MMCam creates its
   own virtual environment and installs `numpy` and `matplotlib`.

### System requirements

- Windows 10 or 11, 64-bit
- Sufficient disk space and throughput for the selected camera — large sensors can produce hundreds of MB per second in live view.

## Quick start

1. Launch MMCam and choose a **work station** (camera and stage preset) in the Settings dialog.
2. Wait for the camera and stages to initialise; live view starts automatically.
3. In the **Camera** tab set the sensor temperature and exposure, then choose binning and a colormap.
4. Adjust the display levels in the histogram; zoom and pan the preview with the mouse.
5. Enable the line profile, **FWHM** and **Focus Center** tools and align the optics with the stage controls.
6. Select an output directory, then press **Single shot** (`S`) or start a **focus scan** (`M`).

> [!TIP]
> No camera connected? Open saved TIFF images with **File → Open** (`Ctrl+O`) and use every
> viewing and analysis tool on them.

### Keyboard shortcuts

| Action | Shortcut | Action | Shortcut |
|---|---|---|---|
| Single shot | `S` | Line profile | `C` |
| Start / stop live view | `L` | FWHM / spot analysis | `F` |
| Start / stop measurement | `M` | Focus Center | `Ctrl+F` |
| Camera test | `Ctrl+T` | Copy spot analysis | `Ctrl+Shift+C` |
| Work station settings | `F2` | Annulus | `A` |
| Open / save image | `Ctrl+O` / `Ctrl+S` | Grid / circle mesh | `Ctrl+G` / `Ctrl+C` |
| User guide | `F1` | Rotate CW / CCW | `Ctrl+R` / `Ctrl+Shift+R` |

## Configuration

### Work stations

A work station is a JSON preset in `src\` that names one camera, its pixel size and up to nine
motor axes. It is selected at start-up and can be changed at any time with `F2`.

```json
{
  "camera": "104",
  "camera_manufacturer": "ADVACAM",
  "pixel_size_um": 55,
  "station": "TIMEPIX",
  "standa_ip": "10.0.0.133",
  "detector": [
    { "SerialNumber": "33181", "StepsPerMM": 200, "Manufacturer": "STANDA" },
    { "SerialNumber": "33262", "StepsPerMM": 400, "Manufacturer": "STANDA" },
    { "SerialNumber": "None",  "StepsPerMM": 800, "Manufacturer": "STANDA" }
  ],
  "optics": [ ... ],
  "aux":    [ ... ]
}
```

| Key | Meaning |
|---|---|
| `camera`, `camera_manufacturer` | Identifier and manufacturer of the camera to connect. |
| `pixel_size_um` | Physical pixel size; used for every length in µm (scale bar, FWHM, HEW, …). |
| `station` | Display name of the preset. |
| `standa_ip` | Optional — address of a Standa Ethernet controller (omit for USB). |
| `detector`, `optics`, `aux` | Three axes (X, Y, Z) per group: serial number, calibration in steps/mm and manufacturer. Use `"None"` for an unused axis. |

> [!WARNING]
> Do not change `StepsPerMM` without a validated calibration — a wrong value moves the stage to
> incorrect positions and makes scan results invalid.

### Settings and logs

| File | Purpose |
|---|---|
| `MMCam.ini` | Remembered user settings (exposure, temperature, colormap, tools, orientation) and advanced options such as `binning_sum_mode` and `median_blur_ksize`. |
| `GenerateReport.ini` | Fields and folders remembered by the report dialog. |
| `src\*.json` | Work station presets. |
| `src\camera_test_limits.json` | Pass/fail limits for the camera test, per camera model or serial number. |
| `MMCam.log` | Technical log — please attach it to bug reports. |

## Output files

| Created by | File(s) |
|---|---|
| Single shot | `ss_<time>_<exposure>us.tif` — post-processed, oriented 16-bit TIFF |
| Live view (saving enabled) | `lv_<time>_<exposure>us_<frame>_<W>x<H>.tif` |
| Focus scan | Raw `img_*.tif` per step, `metadata_*.json`, `measurement_result_*.txt` and a `.bmp` plot |
| Camera test | `<Label>_<yyyyMMdd_HHmmss>/` with `plan.json`, `run_info.json`, `manifest.csv`, `log.txt`, raw `frames/`, `analysis/` and `report.html` |
| Spectroscopy | `spectroscopy_histogram_*.csv` / `.txt` |
| Report | PDF plus a `ReportGeneration_*` folder with the plots and LaTeX source |

## Building from source

### Prerequisites

- **Visual Studio 2022** with the *Desktop development with C++* workload (toolset v143, C++20)
- **vcpkg** with Visual Studio integration — dependencies are restored automatically in manifest mode:
  [wxWidgets](https://www.wxwidgets.org/), [OpenCV](https://opencv.org/),
  [nlohmann/json](https://github.com/nlohmann/json), [RapidXML](https://rapidxml.sourceforge.net/),
  [spdlog](https://github.com/gabime/spdlog)
- **Vendor SDKs**, referenced through environment variables:

  | Variable | SDK |
  |---|---|
  | `MISDK_LATEST` | Moravian Instruments SDK |
  | `XIMEA_LATEST` | Ximea xiAPI |
  | `LIBXIMC_LATEST` | Standa libximc |
  | `ADVACAM_LATEST` | Advacam PIXet Pro SDK |
  | `TUCAM_LATEST` | Tucsen TUCam runtime (headers and import library are in `include\Tucsen` and `lib\`) |

- **Python 3** with `pyserial` (`MMCam/requirements.txt`) for Xeryon stages

### Build

```powershell
git clone https://github.com/AndrejRITE/MMCam.git
```

Open `MMCam.sln` in Visual Studio, select the **Release | x64** configuration and build.
The output is written to `bin\x64\Release`.

### Creating a release

`CreateRelease.ps1` automates the full release pipeline: it stamps the version
(`MAJOR.MINOR.<commit count>`), builds the solution with MSBuild, collects the runtime
dependencies, user guide and report generator, packages them with **Inno Setup**
(`CreateInstaller.iss`), code-signs the installer and publishes it as a GitHub release.
It requires Git, the GitHub CLI (`gh`), 7-Zip, Inno Setup 6 and the code-signing configuration.

## Project structure

```
MMCam/
├── MMCam.sln                     Visual Studio solution
├── MMCam/                        Application sources
│   ├── cApp.*, cMain.*           Application entry point and main window
│   ├── cCamPreview.*             High-performance image preview and overlays
│   ├── cHistogramPanel.*         Histogram and display levels
│   ├── cPreviewTools.*           Line profile, spot analysis, annulus and meshes
│   ├── cCameraTestDialog.*       Camera test UI
│   ├── CameraTest*.*             Camera test engine and analysis
│   ├── cGenerateReportDialog.*   PDF report dialog
│   ├── CameraControl.h           Common camera interface
│   ├── *Control.*                Camera drivers (Moravian, Ximea, Tucsen, Advacam)
│   ├── IMotor*.h, *Motor.*       Stage interface and drivers (Standa, Xeryon)
│   ├── xeryon_*.py, Xeryon.py    Xeryon stage helper scripts
│   └── src/
│       ├── *.json                Work station presets
│       ├── Help/                 Browser-based user guide
│       ├── ReportGenerator/      Python plotting scripts and LaTeX template
│       └── img/                  Icons and images
├── include/, lib/                Third-party headers and libraries
├── redist/                       Visual C++ redistributables
├── CreateRelease.ps1             Build, package, sign and publish script
└── CreateInstaller.iss           Inno Setup installer script
```

## Documentation

MMCam ships with a complete, offline user guide covering every feature — camera control,
spot-analysis definitions, focus scans, camera tests, spectroscopy, reports and troubleshooting.
Open it from **Help → About MMCam** or press `F1`. The source is in
[`MMCam/src/Help/index.html`](MMCam/src/Help/index.html).

## Support

When reporting a problem, include the application version (**Help → Application Version**),
the work station preset used, a description of the steps to reproduce it and the `MMCam.log` file.

## License

Copyright © Rigaku Innovative Technologies Europe s.r.o. All rights reserved.

This is proprietary software. Redistribution, reverse engineering, decompilation or modification is
not permitted without a separate written agreement. See [License.txt](License.txt) for the full terms.
