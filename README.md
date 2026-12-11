# VFD HCS-12SS59T

Arduino test program for the Samsung **HCS-12SS59T**, a 12-digit, 16-segment green vacuum fluorescent display (VFD) with a built-in controller.

![Schematic](doc/schematic.svg)

## 3D Model

3D model of the HCS-12SS59T for enclosure and PCB design, in millimetres. Overall size including pins: 100 × 23.8 × 14.3 mm.

| Front | Back |
|---|---|
| ![3D model, front](doc/HCS-12SS59T_v2_preview.png) | ![3D model, back with pins](doc/HCS-12SS59T_v2_back.png) |

- [doc/HCS-12SS59T_v2.stl](doc/HCS-12SS59T_v2.stl): STL, **opens in GitHub's interactive 3D viewer** (no colours)
- [doc/HCS-12SS59T_v2.step](doc/HCS-12SS59T_v2.step): STEP (AP214), for CAD such as FreeCAD, Fusion or KiCad
- [doc/HCS-12SS59T_v2_OBJ.zip](doc/HCS-12SS59T_v2_OBJ.zip): OBJ with materials (`.obj` + `.mtl`), for rendering and visualization

## Hardware

- **Arduino Uno / Nano or Pro Micro, 5 V version only.** The VFD needs HIGH ≥ 3.5 V (0.7 × VDD), so 3.3 V boards need a level shifter (e.g. 74HCT125 at 5 V).
- **Power supply A:** 5 V for logic (VDD) and filament.
- **Power supply B:** ≈36 V for the display voltage (VEE). Adjust so that pin 6 sees ≈34 V.
- Support parts: R1 8.2 kΩ + C1 82 pF (oscillator), R2 470 Ω + C2 100 nF/63 V (VDISP), R3 12 Ω/0.5 W (filament), C3 100 nF (VDD).

Apply VEE only after VDD: switch on A first, then B; switch off in reverse order.

| Signal | VFD pin | Uno / Nano | Pro Micro |
|---|---|---|---|
| DIN | 12 | D11 (MOSI) | 16 (MOSI) |
| CLK | 11 | D13 (SCK) | 15 (SCK) |
| CS | 10 | D10 | 10 |
| RST | 9 | D9 | 9 |
| GND | 7 | GND | GND |

Full wiring, support circuit and notes: [doc/schematic.svg](doc/schematic.svg).

## Ratings (datasheet)

| | Min | Typ | Max |
|---|---|---|---|
| VDD logic | 4.5 V | 5.0 V | 5.5 V |
| VEE display | 30.6 V | 34 V | 37.4 V (abs. max. 45 V) |
| Filament Ef | 3.24 V | 3.6 V | 3.96 V (≈125 mA) |

## Software

[code/code.ino](code/code.ino), pins and settings in [code/config.h](code/config.h). No external libraries.

Board in the Arduino IDE:

- Uno: `arduino:avr:uno`, Nano: `arduino:avr:nano`
- Pro Micro: `arduino:avr:leonardo` (or the SparkFun core, `SparkFun:avr:promicro:cpu=16MHzatmega32U4`)

The test runs in a loop: all segments on, welcome text, character set, brightness 0–15, scrolling text, uptime. The serial monitor (115200 baud) shows the current step.

## Protocol

- SPI mode 3, LSB first, max. 2 MHz.
- 8 µs pause after each byte (tDOFF), 16 µs before raising CS (tCSH).
- Commands: `0x10` DCRAM, `0x20` CGRAM, `0x30` ADRAM, `0x50` brightness (0–15), `0x60` number of digits, `0x70` lights (normal / all off / all on).
- After reset the controller is set to 16 digits; set it to 12.
- Character set: ASCII 32–95; lowercase is shown as uppercase.

## References

- Datasheet (Pollin): https://www.pollin.de/productdownloads/D121466D.PDF
- qrti/VFD-HCS-12SS59T (Arduino Mega, MIT): https://github.com/qrti/VFD-HCS-12SS59T

## License

MIT, see [LICENSE](LICENSE).
