# Sentinel — ESP32 pinout

Board: **ESP32-WROOM-32D DevKit, 38 pins, USB-C** (photo:
`figures/20261203_211207.jpg`). The firmware source of truth is
`firmware/include/pins.h`; keep this table in sync with it.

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
| Cam servo (Parallax #900-00005) signal | 26 | in use | servo powered from its own 5 V buck, common GND |
| Pawl servo (DF9GMS) signal | 27 | in use | same 5 V servo buck |
| L298N ENA (PWM) | 25 | in use | remove ENA jumper; 10 kΩ pull-down to GND recommended (pin floats during reset) |
| L298N IN1 | 33 | in use | |
| L298N IN2 | 32 | in use | |
| Motor encoder A | 18 | in use | encoder VCC = **3.3 V** (outputs not 5 V-safe for the ESP32) |
| Motor encoder B | 19 | in use | |
| HX711 DOUT | 16 | planned | |
| HX711 SCK | 17 | planned | |
| Battery voltage (47k/10k divider) | 35 | planned | ADC1_CH7; 12.8 V → ≈2.24 V at the pin |
| Free | 4, 13, 21, 22, 23, 34, 36, 39 | — | 21/22 kept for I²C if needed |

## Pins avoided and why

- **6–11**: connected to the module's SPI flash. Never use.
- **0, 2, 5, 12, 15**: strapping pins; external loads can stop the board booting.
- **1, 3**: USB serial console.
- **14**: outputs a PWM burst at boot, so it is not used to drive actuators.
- **34, 35, 36, 39**: input only and no internal pull-up; good for ADC.
- **ADC2 pins** (0, 2, 4, 12–15, 25–27) cannot read analog while Wi-Fi is on, so analog inputs use ADC1 only (GPIO 32–39).

## Power

- 12 V battery → fuse (3–5 A) → L298N motor supply.
- 12 V → buck 5 V #1 → ESP32 `5V` pin (logic) and L298N 5 V logic (5V-EN jumper removed).
- 12 V → buck 5 V #2 → both servos.
- All grounds common.
