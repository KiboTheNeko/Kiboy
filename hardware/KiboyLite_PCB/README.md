# KiboyLite PCB (v1)

140 x 95 mm, 2 layers. **Status: routed, ground pours on both layers, 0 unconnected. Check the items below before ordering.**

The last DRC has 2 thermal-relief errors (one spoke instead of two on the GND pads of C3 and C13) and 10 silkscreen warnings.

Tracks: power mostly 0.8 mm (0.6 mm at some necks), signals 0.2 mm or wider. Routed with Freerouting.

## Power

2S Li-ion (7.4 V) -> J1 (JST-XH 3-pin, balance lead: `-  NC  +`) -> SW1 (latching) -> AMS1117-5.0 -> 5 V rail (Nano, buttons, module headers) -> AMS1117-3.3 -> 3.3 V rail (OLED).

- No reverse-polarity, fuse or low-voltage cutoff on the board. Check J1 polarity with a meter before plugging in, and do not leave the pack switched on to drain.
- SW1: check with a meter which latch position is ON before soldering.
- The Nano's own 3V3 pin is not connected.

## Pins added beyond the firmware

| Connector | Order on board | Nano pin |
|---|---|---|
| J2 mic | AO, G, +, DO (DO unused) | A0 |
| J3 touch | SIG, VCC, GND | D8 |
| J4 IR | VCC, GND, OUT | D12 |
| J5 PvP | 5V, GND, A2, A3 | A2, A3 |

Module pin orders differ between sellers. Compare with your modules before plugging them in.

The firmware does not yet use D8, D12, A2 or A3.

## Parts

- Through-hole, except U1 and U2 (AMS1117 in SOT-223, hand-solderable).
- C9-C14 are 22 nF across each button's 10 k pull-down.

## Third-party footprints and models (in `lib/`)

| Part | Source | License |
|---|---|---|
| Arduino Nano STEP | github.com/PantsForBirds/kicad-libs | MIT |
| OLED footprint and STEP | github.com/andmev/xbike | Apache-2.0 |
| Latching switch footprint and STEP | github.com/taka-tuos/MiXiR-IIf | none stated |
| Everything else | KiCad official libraries | CC-BY-SA 4.0 with exception |

Measure the real OLED module and latching switch against the footprints before ordering.
