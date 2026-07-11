# Oh No, Not Another Microwave Spot Welder

Everyone rewinds the transformer. This project goes one step further and
**reuses the microwave's own control board** as the spot welder controller —
display, piezo, relays, zero-cross detection and all — by
replacing the firmware in its Toshiba TMP89FM42 microcontroller.

![Finished spot welder enclosure](docs/enclosure_finished.jpg)

> ⚠️ **This project switches mains voltage** and drives a rewound microwave
> oven transformer capable of welding metal. Mistakes can be lethal. Only the
> optocoupler-isolated low-voltage side is safe to probe. Build at your own
> risk.

## Why reuse the microwave PCB?

The control board already has everything a spot welder controller needs:

- **Zero-cross detection** — welds start and stop at mains zero, for
  consistent energy per weld and less relay contact wear
- **Door switch** — a hardware safety interlock in the AC path: the relay
  can only conduct while the switch is physically closed
- **4-digit 7-segment display** with colon
- **Piezo speaker** for feedback
- **Relays** and their driver circuitry, including a hardware arming chain
  that drops the weld relay if the MCU stops actively driving it
- **A perfectly usable MCU** — Toshiba TMP89FM42 (TLCS-870/C1, 8-bit,
  32 KB flash, 2 KB RAM)

The one hardware modification: the microwave's original button/membrane
panel is replaced with a **rotary encoder with push button** (plus a
trigger button), wired to the same MCU inputs — see
[docs/pinout.md](docs/pinout.md#control--input-pins). That's what the
firmware's settings menu is built around.

## Compatible boards

Samsung brands and populates these boards differently per country and
feature set (grill, convection, …), so there are many model numbers with
(near-)identical mainboards. Known candidates:

`MW73BD` · `MS40J5133BG/FA` · `ME0113M/XFA` · `MW0113M/XFA` ·
`MG23A7013CT/EG` · `MS23K3513AS` · `MG23A7013CT/EC` · `MS23K3513AW/EC`

…and many more. Look for a board with the **TMP89FM42** MCU.

I could not find a schematic for my exact PCB
([front](docs/product-jpeg-1000x1000.jpg) ·
[back](docs/back.jpg)). The closest published schematic
is the older [MW73E-WB](docs/samsung_mw73e-wb_schematic.pdf),
which is very similar — my board differs mainly in having two optocouplers
and the TMP89FM42.

![Back of the control PCB](docs/back.jpg)

## Firmware features

- Three-parameter weld cycle: **P.1** (pre-weld pulse), **dLAy** (pause),
  **P.2** (main weld pulse), 0–5000 ms each, set via encoder menu
- **Zero-cross synchronized switching** — relay contacts close and open at
  mains zero, compensating for the relay's operate/release times
- **Hold-to-fire**: the trigger must be held for the whole cycle; releasing
  it aborts instantly
- Settings **persist in flash** with wear leveling (>100k saves)
- Built-in test modes (relay timing, timer diagnostics, zero-cross monitor)
  selectable at compile time

## Getting started

### 1. Build the firmware

Open the project in the Toshiba **Integrated Development Environment**
(*TLCS-870/C1 Series*, part no. **SW00MN0-ZCC**, V2.41 — includes the C
compiler; runs on Windows 11) and build. The result is an Intel HEX
(`.h16`) file. A prebuilt image ships in
[`firmware/release/spotwelder.h16`](firmware/release/) if you just want to
flash.

### 2. Flash the firmware

Two options — the official Toshiba tool, or this repo's Arduino-based
programmer. Both talk to the chip's Serial PROM (bootloader) mode over the
same four signals: MODE, RESET, TXD0, RXD0 (see
[docs/pinout.md](docs/pinout.md#programming-interface-serial-prom-mode)).

#### Option A — Toshiba Flash Programmer (official)

Use the Toshiba **Flash Programmer** (*TLCS-870/C1 Series / TX Family /
TXZ+ Family*, part no. **SW00FN0-ZCC**, V4.60 or later) with a
serial adapter wired to the programming header. Load the `.h16`, erase,
program, verify — all from the GUI.

#### Option B — Arduino UNO + Python (this repo)

No official adapter needed — an Arduino UNO does the job:

1. Flash [`arduino_programmer/arduino_programmer.ino`](arduino_programmer/)
   to the UNO (requires the **AltSoftSerial** library) and wire it to the
   PCB — 6 wires (MODE, RESET, TXD0, RXD0, GND, 5V); see
   [docs/pinout.md](docs/pinout.md#programming-interface-serial-prom-mode).
2. With Python 3 + `pyserial` (`pip install pyserial`):

   ```
   python flash_firmware.py [PORT] [HEXFILE]
   ```

   | Argument | Default | Meaning |
   |----------|---------|---------|
   | `PORT` | `COM9` | Serial port of the Arduino programmer |
   | `HEXFILE` | `firmware/release/spotwelder.h16` | Intel HEX image to flash |

   ```console
   # flash the prebuilt release image
   python flash_firmware.py COM5

   # flash your own build
   python flash_firmware.py COM5 path/to/your.h16
   ```

   The script runs the complete cycle unattended — enter PROM mode, **chip
   erase**, write all records, verify the flash checksum, and reboot the
   chip into the new firmware. Progress is printed throughout. If entering
   PROM mode fails (`READY` never appears), power-cycle the board and run it
   again — the first entry attempt is occasionally flaky.

## Documentation

| Document | Contents |
|----------|----------|
| [docs/pinout.md](docs/pinout.md) | Full pin reference: relays, zero-cross circuit, display, encoder, programming header |
| [docs/TMP89FM42_protocol.md](docs/TMP89FM42_protocol.md) | Serial PROM (bootloader) protocol, including behavior the datasheet doesn't document |
| [docs/TMP89FM42UG_datasheet_en_20090716.pdf](docs/TMP89FM42UG_datasheet_en_20090716.pdf) | Toshiba TMP89FM42 datasheet |
| [firmware/src/](firmware/src/) | Firmware source — non-blocking state machines throughout |
