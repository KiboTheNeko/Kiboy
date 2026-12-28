# KiboyLite

Welcome to the KiboyLite project repository! This project follows a standard hardware + software split scheme.

## Overview

KiboyLite is an open-source handheld device. This repository contains the firmware source code, hardware design files, and related documentation.

## Repository Structure

- `firmware/` - PlatformIO project containing all C++ source code and library dependencies.
- `hardware/` - Schematics, PCBs, and 3D enclosure files.
- `docs/` - General project documentation, wiring guides, and developer notes.

## Building the Firmware

```bash
cd firmware
pio run                                    # build
pio run -t upload                          # flash the Arduino Nano
SIMAVR=/path/to/simavr test/sim/run.sh     # optional: check all games in the simulator
```

Games run at 61 frames per second on a small real-time kernel, described in [docs/project.md](docs/project.md).
This branch adds three games from the original KiBOY: F1Racing, IRHello and MicDice.

## Hardware Designs

This section covers the physical design files for KiboyLite.

### Schematics

Schematic diagram: pending.

### PCB Render

![PCB Render](docs/PCB.png)

### PCB Layout

![PCB Layout](docs/PCB%20Layout.png)

### 3D Render

![3D Render](docs/Tinker%20Cad.jpeg)

### VeroBoard Prototype

![VeroBoard Prototype](docs/VeroBoard%20Prototype.jpg)
