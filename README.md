# Sentinel

Sentinel is an electric, automatic assisted-braking belay device ("electric
Grigri") built around an ESP32. A DC gear motor with an encoder drives a
V-groove wheel that pays out and takes in rope, a servo-positioned cam clamps
the rope in a fall, a spring-engaged pawl and ratchet lock the wheel, and a
load cell measures rope tension.

Master's Thesis project (NTNU Trondheim, Erasmus from UPC), supervised by
Amund Skavhaug. Experimental prototype — not for loading with a person.

**Project summary and current state:** [`SENTINEL_PROJECT_OVERVIEW.md`](SENTINEL_PROJECT_OVERVIEW.md)
(the reference document; it is updated whenever the project changes).

## Repository structure

- `firmware/` — ESP32 firmware (PlatformIO). See `firmware/README.md`.
- `thesis/` — the Master's Thesis and project proposal (LaTeX).
- `docs/` — engineering documentation (not the thesis).
  - `docs/hardware/pinout.md` — ESP32 pin assignment and board header map.
  - `docs/hardware/bench_wiring.md` — step-by-step wiring and power protection.
  - `docs/DEV_LOG.md` — running history of decisions and changes.
- `CLAUDE.md` / `.cursorrules` — rules for AI coding agents (same content).
- `CAD/` — mechanical CAD (local only, not tracked in git).

## Hardware connections (pinout)

How to connect every part to the **ESP32-WROOM-32D DevKit (38 pins)**. The
source of truth in code is [`firmware/include/pins.h`](firmware/include/pins.h);
board header map and reasons for each pin: [`docs/hardware/pinout.md`](docs/hardware/pinout.md);
step-by-step wiring for each bench test: [`docs/hardware/bench_wiring.md`](docs/hardware/bench_wiring.md).

> **Before connecting anything:** everything unpowered, **all grounds
> common**, the buck converter already set to **5.0 V**, and the battery
> **not on charge** (14.4 V is above the motor driver limit).

### Summary by GPIO

| GPIO | Connects to | Status |
|---|---|---|
| 26 | Cam servo signal (Parallax Standard) | in use |
| 27 | Pawl servo signal (DF9GMS) | in use |
| 25 | TB6612FNG `PWMA` (motor speed, 20 kHz) | in use |
| 33 | TB6612FNG `AIN1` (direction) | in use |
| 32 | TB6612FNG `AIN2` (direction) | in use |
| 23 | TB6612FNG `STBY` + **10 kΩ to GND** | in use |
| 18 | Motor encoder A | in use |
| 19 | Motor encoder B | in use |
| 35 | Battery divider (47 kΩ / 10 kΩ joint) | in use |
| 16 | HX711 `DT` / `DOUT` (load cell) | planned |
| 17 | HX711 `SCK` (load cell) | planned |
| 4, 13, 21, 22, 34, 36, 39 | free (21/22 kept for I²C) | — |

Never use: 6–11 (flash), 0/2/5/12/15 (boot strapping), 1/3 (USB serial),
14 (pulses at boot).

### Motor driver — SparkFun TB6612FNG (channel A)

| TB6612FNG pin | Connect to |
|---|---|
| `VM` | 12 V battery + (through fuse F2 2 A), 100 µF / 25 V to GND close to the board |
| `VCC` | ESP32 **3V3** (logic supply) |
| `GND` | common GND |
| `PWMA` | GPIO 25 |
| `AIN1` | GPIO 33 |
| `AIN2` | GPIO 32 |
| `STBY` | GPIO 23, **plus a 10 kΩ resistor from STBY to GND** (motor stays off during reset) |
| `A01` / `A02` | motor terminals M1 / M2 |
| `B…` pins | unused |

### Motor encoder — GM25-370 hall encoder

Read the labels on the encoder's small PCB: wire colours vary between sellers.

| Encoder pin | Connect to |
|---|---|
| `VCC` | ESP32 **3V3** (not 5 V: the outputs would reach 5 V and damage the ESP32) |
| `GND` | common GND |
| `A` (C1 / H1) | GPIO 18 |
| `B` (C2 / H2) | GPIO 19 |
| `M1` / `M2` | motor power: to TB6612FNG `A01` / `A02` (see above) |

### Servos

| Wire | Cam servo (Parallax Standard) | Pawl servo (DF9GMS) |
|---|---|---|
| Signal (white / yellow / orange) | GPIO 26 | GPIO 27 |
| + 5 V (red) | buck **5.0 V** out | buck **5.0 V** out |
| GND (black / brown) | common GND | common GND |

1000 µF / 16 V electrolytic across servo + and GND, close to the servos
(stripe = negative).

### Battery voltage sensor (divider)

```
battery + (after fuse and switch) ─[47 kΩ]─┬─► GPIO 35
                                           ├─[100 nF]─ GND
                                           └─[10 kΩ]── GND
```
Check with a multimeter **before** connecting GPIO 35: the joint must read
≈ battery ÷ 5.7 (≈ 2.2 V). About 10 V means the resistors are swapped.

### Load cell — HX711 (planned)

| HX711 pin | Connect to |
|---|---|
| `VCC` | ESP32 3V3 |
| `GND` | common GND |
| `DT` / `DOUT` | GPIO 16 |
| `SCK` | GPIO 17 |
| `E+ E− A+ A−` | load-cell wires (commonly red E+, black E−, green A+, white A−: check the cell's datasheet) |

### Power

```
battery + ─[F1 3 A]─[switch]─┬─[F2 2 A]──► TB6612FNG VM
                             ├─[F3 2 A]──► DFR0379 buck IN+ ─► OUT 5.0 V ─┬─► servos (+)
                             │                                            └─► ESP32 5V pin (only without USB)
                             └─[47 kΩ]─► battery divider (GPIO 35)
battery − ─────────────────────► common GND: TB6612FNG, buck, ESP32, servos, encoder, HX711
```

- 3.3 V devices (TB6612FNG logic, encoder, HX711) take power from the ESP32 `3V3` pin.
- With the ESP32 on **USB**, do not also connect the buck to its `5V` pin:
  connect only GND.
- Fuse and capacitor values are a proposal; details in
  [`docs/hardware/bench_wiring.md`](docs/hardware/bench_wiring.md) §7.

## Firmware quick start

```bash
cd firmware
pio run -e sentinel -t upload -t monitor        # main program
pio run -e bench_system -t upload -t monitor    # servos + motor together
```

All programs and their guides: [`firmware/README.md`](firmware/README.md).
Or open `Sentinel.code-workspace` in VS Code with the PlatformIO extension.
