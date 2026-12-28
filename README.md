# Kiboy

Welcome to the Kiboy project repository! This project follows a standard hardware + software split scheme.

## Overview

Kiboy (formerly KiboyLite) is an open-source handheld game console. This repository contains the firmware source code, hardware design files, and related documentation.

## Repository Structure

- `firmware/` - PlatformIO project containing all C++ source code and library dependencies.
- `hardware/` - Schematics, PCBs, and 3D enclosure files.
- `docs/` - General project documentation, wiring guides, and developer notes.

## Building the Firmware

```bash
cd firmware
pio run                                    # build
pio run -t upload                          # flash the Arduino Nano
test/host/run.sh                           # optional: test the rules of all games on the PC
SIMAVR=/path/to/simavr test/sim/run.sh     # optional: check speed and picture in the simulator
```

Nine complete games run at 61 frames per second on a small real-time kernel and fit in an Arduino Nano.
Controls and design are described in [docs/project.md](docs/project.md).
Three early demos (F1Racing, IRHello, MicDice) are on the `Extra-Games` branch.

## Hardware Designs

This section covers the physical design files for Kiboy.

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
