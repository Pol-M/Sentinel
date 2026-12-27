# Sentinel — ESP32 pinout

Board: **ESP32-WROOM-32D DevKit, 38 pins, USB-C** (photo:
`firmware/figures/20261203_211207.jpg`). The firmware source of truth is
`firmware/include/pins.h`; keep this table, and the connection tables in
the root `README.md`, in sync with it.

## Board header (as printed on the silkscreen)

| Left side (USB at top) | Right side |
|---|---|
| CLK (GPIO 6, flash) | 5V |
| D0 (GPIO 7, flash) | CMD (GPIO 11, flash) |
| D1 (GPIO 8, flash) | D3 (GPIO 10, flash) |
| 15 (strapping) | D2 (GPIO 9, flash) |
| 2 (strapping) | 13 |
| 0 (strapping, BOOT button) | GND |
| 4 | 12 (strapping) |
| 16 | 14 (PWM at boot) |
| 17 | 27 |
| 5 (strapping) | 26 |
| 18 | 25 |
| 19 | 33 |
| GND | 32 |
| 21 | 35 (input only — silkscreen in the photo reads like "25") |
| RX (GPIO 3, USB serial) | 34 (input only) |
| TX (GPIO 1, USB serial) | VN (GPIO 39, input only) |
| 22 | VP (GPIO 36, input only) |
| 23 | EN (reset) |
| GND | 3V3 |

## Assignment

| Function | GPIO | Status | Notes |
|---|---|---|---|
| Cam servo (Parallax Standard Servo, positional) signal | 26 | in use | servo 5 V from the DFR0379 buck, common GND |
| Pawl servo (DF9GMS) signal | 27 | in use | same DFR0379 5 V rail |
| TB6612FNG PWMA | 25 | in use | PWM, 20 kHz |
| TB6612FNG AIN1 | 33 | in use | direction |
| TB6612FNG AIN2 | 32 | in use | direction |
| TB6612FNG STBY | 23 | in use | high = enabled; 10 kΩ pull-down to GND recommended (pin floats during reset) |
| Motor encoder A | 18 | in use | encoder VCC = **3.3 V** (outputs not 5 V-safe for the ESP32) |
| Motor encoder B | 19 | in use | |
| HX711 DOUT | 16 | planned | |
| HX711 SCK | 17 | planned | |
| Battery voltage (47k/10k divider) | 35 | **used** (2026-12-24, `lib/Battery`; build: `bench_wiring.md` §6) | ADC1_CH7; 12.8 V → ≈2.24 V at the pin |
| Free | 4, 13, 21, 22, 34, 36, 39 | — | 21/22 kept for I²C if needed |

## Pins avoided and why

- **6–11**: connected to the module's SPI flash. Never use.
- **0, 2, 5, 12, 15**: strapping pins; external loads can stop the board booting.
- **1, 3**: USB serial console.
- **14**: outputs a PWM burst at boot, so it is not used to drive actuators.
- **34, 35, 36, 39**: input only and no internal pull-up; good for ADC.
- **ADC2 pins** (0, 2, 4, 12–15, 25–27) cannot read analog while Wi-Fi is on, so analog inputs use ADC1 only (GPIO 32–39).

## Power

- 12 V battery → fuse F1 3 A → switch → (fuse F2 2 A) → TB6612FNG `VM` (protection: `bench_wiring.md` §7) (motor power; VM max 13.5 V recommended, 15 V absolute — **never run with a charger connected**).
- 12 V → **DFR0379** buck (LM2596, adjustable, 3 A max) set to **5.0 V** →
  ESP32 `5V` pin + both servos.
  - **Set and check 5.0 V on the DFR0379 display/multimeter BEFORE
    connecting the ESP32.** It is adjustable up to 37 V and a wrong setting
    destroys the board.
  - Servo current peaks on the same rail can reset the ESP32 (brown-out):
    add a large electrolytic capacitor (≈ 1000 µF, ≥ 10 V) at the servo
    supply and keep servo and ESP32 wires separate back to the buck.
- TB6612FNG logic `VCC` → ESP32 **3.3 V** (VCC range 2.7–5.5 V).
- All grounds common (battery −, buck, TB6612FNG, ESP32, servos).
- Step-by-step bench wiring: `docs/hardware/bench_wiring.md`.
