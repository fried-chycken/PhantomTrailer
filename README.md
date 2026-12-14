<!--
SPDX-FileCopyrightText: 2026 PhantomTrailer contributors
SPDX-License-Identifier: CC-BY-SA-4.0
-->

# PhantomTrailer

Electric assist for three-wheeled cargo bike trailers (e.g. Carla Cargo, AleXargo) using draft force control.

**[Web tool](https://fried-chycken.github.io/PhantomTrailer/app/)** (parameters, live view, logs, firmware update – Chrome/Edge) · **[Build guide](https://fried-chycken.github.io/PhantomTrailer/)** (German)

> **Status: work in progress.** Hardware and firmware have not been tested on a vehicle yet. Use at your own risk.

## How it works

- A hub motor in the trailer's front wheel is driven by a standard e-bike BLDC controller.
- A load cell in the hitch measures the draft force between bike and trailer.
- An Arduino Nano controls the motor so that only a small residual draft force (approx. 5 N) remains. The drawbar stays stretched for stability.
- No pedal sensor (PAS) and no wheel speed sensor are needed.
- If the trailer overruns the bike, a switch at the drawbar cuts the motor directly at the controller, independent of the software.

## Main components

- Arduino Nano (ATmega328P), HX711 load cell amplifier, load cell (e.g. DYMH-106)
- BLDC controller with analog throttle input (1.1-4.2 V) and low brake input
- 36 V e-bike battery, 20" hub motor
- WS2812 LED strip (10 LEDs) as status and assist level display

## Documentation

The build guide is in German: **[docs/](docs/README.md)**

It covers components, wiring, load cell calibration, controller setup, firmware usage and step-by-step commissioning.

## Firmware

PlatformIO project for the Arduino Nano (`src/main.cpp`).

```
pio run -e nano_new -t upload     # Nano with Optiboot
pio run -e nano_old -t upload     # clones with old bootloader
pio device monitor                # 250000 baud, type h for help
```

Prebuilt `.hex` files are attached to each [release](../../releases) and can be flashed with the browser tool below, no PlatformIO needed.

Parameters (calibration, controller gains) are set via serial commands and stored in EEPROM. See [docs/07-firmware.md](docs/07-firmware.md).

A browser-based tool for parameters, live view, log analysis and firmware update (Chrome/Edge, Web Serial) is available at **https://fried-chycken.github.io/PhantomTrailer/app/**. It is a single file ([docs/app/index.html](docs/app/index.html)) and also works offline when opened locally.

## License
- Firmware (`src/`): GPL-3.0-or-later, see [LICENSE](LICENSE) / [LICENSES/GPL-3.0-or-later.txt](LICENSES/GPL-3.0-or-later.txt)
- Documentation (`docs/`, this README): CC BY-SA 4.0, see [LICENSES/CC-BY-SA-4.0.txt](LICENSES/CC-BY-SA-4.0.txt)
- Hardware (schematics, PCB if any): CERN-OHL-S-2.0, see [LICENSES/CERN-OHL-S-2.0.txt](LICENSES/CERN-OHL-S-2.0.txt)

Third-party libraries keep their own licenses. The motor controller datasheet (Pollin Electronic) is not covered and must not be redistributed.
