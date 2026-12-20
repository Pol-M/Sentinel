# Sentinel — Bench wiring guide

*Created 2026-12-06. How to wire the parts for the bench tests, step by
step. Pins: `docs/hardware/pinout.md` / `firmware/include/pins.h`.*

Parts: ESP32-WROOM-32D DevKit, SparkFun TB6612FNG motor driver, GM25-370 motor with hall
encoder, Parallax Standard servo (cam), DF9GMS servo (pawl), DFRobot DFR0379 buck,
Biltema 12 V 1.2 Ah VRLA battery (or a 12 V bench supply), fuse.

## 0. Rules for every test

1. **Wire with everything unpowered** (battery disconnected, USB unplugged).
2. **All grounds common**: battery −, DFR0379 OUT−/IN−, TB6612 GND, ESP32
   GND, servo GND. Without a common ground the signals mean nothing.
3. While the ESP32 is on **USB**, do **not** also feed its `5V` pin from the
   buck (two 5 V sources fighting, possible back-feed into the PC). On USB,
   connect only **GND** between the buck and the ESP32.
4. **Fuse** (2–3 A) right after the battery + terminal.
5. Battery **not on charge** while connected: charging voltage (≈ 14.4 V)
   exceeds the TB6612FNG recommended maximum (13.5 V).
6. Actuators unmounted first: servo horns free, motor without wheel.

## 1. Set the DFR0379 to 5.0 V (do this first, once)

```
12 V (+) ──fuse──► DFR0379 IN+
12 V (−) ────────► DFR0379 IN−
                   DFR0379 OUT+/OUT− : NOTHING connected
```
1. Power on. The display shows a voltage; its button switches between
   input and output reading. Select **output**.
2. Turn the potentiometer until the output reads **5.0 V**.
   (Multi-turn pot: it may need many turns.)
3. Confirm with a multimeter on OUT+/OUT−.
4. Power off. Only now connect loads. Re-check after any knock to the pot.

## 2. Servo test (one servo at a time)

ESP32 powered by **USB**. Servo powered by the **DFR0379 at 5 V**.

```
                 DFR0379 OUT+ (5.0 V) ───────────────► servo red (+)
                 DFR0379 OUT− (GND) ──┬──────────────► servo brown/black (−)
                                      └──────────────► ESP32 GND
  ESP32 GPIO 26 (cam, Parallax) ─────────────────────► servo signal (white/yellow/orange)
  ESP32 GPIO 27 (pawl, DF9GMS)  ─────────────────────► servo signal

  1000 µF / ≥10 V electrolytic across OUT+/OUT− near the servos (− to GND!)
```
- Both servos (preferred): `pio run -e bench_servos -t upload -t monitor`
  — keys and procedure in `docs/bench/servo_tester.md`. Both signals can
  stay connected.
- Older one-servo tests: `bench_servo_cam`, `bench_servo_pawl`.
- For a quick check of one small, unloaded servo, the ESP32 `5V` pin (from
  USB) can power it instead of the buck. If the board resets when the servo
  moves, use the buck.

## 3. Motor + encoder test

ESP32 on **USB**; motor power from the **12 V** source.

```
12 V (+) ──fuse 2–3 A──► TB6612 VM
                         TB6612 VM ─┤├─ GND : 100 µF / ≥25 V close to the module
12 V (−) ──────────────► TB6612 GND ── ESP32 GND (common ground)

ESP32 3V3     ─► TB6612 VCC          (logic supply)
ESP32 GPIO 25 ─► TB6612 PWMA
ESP32 GPIO 33 ─► TB6612 AIN1
ESP32 GPIO 32 ─► TB6612 AIN2
ESP32 GPIO 23 ─► TB6612 STBY   + 10 kΩ from STBY to GND (keeps the motor off during reset)

TB6612 A01 ─► motor terminal M1 (M+)      (AO1 in the datasheet)
TB6612 A02 ─► motor terminal M2 (M−)

Encoder (6-wire connector on the motor; read the labels on its small PCB,
wire colours vary between sellers):
  encoder VCC ─► ESP32 3V3   (NOT 5 V: the outputs would reach 5 V)
  encoder GND ─► GND
  encoder A (C1/H1) ─► ESP32 GPIO 18
  encoder B (C2/H2) ─► ESP32 GPIO 19
```
- `pio run -e bench_motor -t upload -t monitor` — single-key tester; how
  the driver works, keys and procedure in `docs/bench/motor_tester.md`.
- If `count` goes down when running forward, swap A/B (or ignore: the
  firmware can invert it later).
- Channel B of the TB6612 (BIN1/BIN2/PWMB/B01/B02) stays unused. If the
  motor needs more than 1.2 A, A and B can be paralleled (to be decided).
- If the motor stops by itself and the TB6612 is hot → thermal shutdown /
  over-current: stop, the motor is drawing too much.

## 4. Everything together on 12 V (no USB)

```
                      ┌──► TB6612 VM  (motor)
battery + ──fuse──────┤
                      └──► DFR0379 IN+ ──► OUT+ 5.0 V ─┬─► ESP32 5V pin
                                                       ├─► servo cam (+)
                                                       └─► servo pawl (+)   + 1000 µF
battery − ────────────────► common GND (star point): TB6612 GND, DFR0379 IN−/OUT−,
                            ESP32 GND, servo GNDs, encoder GND
```
- Signals as in §2 and §3; encoder and TB6612 VCC from ESP32 3V3.
- Run separate wires from the DFR0379 output to the ESP32 and to the
  servos (not daisy-chained), so servo current peaks do not reset the ESP32.
- To program/monitor in this configuration, **unplug the buck from the
  ESP32 5V pin first**, then plug USB (rule 0.3). A USB isolator or a cable
  with the 5 V line cut avoids this.

## 5. Battery: how charged is it?

Biltema 80-424: 12 V, 1.2 Ah, VRLA (sealed lead-acid / AGM).

### 5.1 Resting voltage (quick check)
Disconnect everything and let the battery rest **≥ 2–4 h** (ideally longer)
without charge or load. Measure with a multimeter on DC 20 V range:

| Resting voltage | Approx. state of charge |
|---|---|
| ≥ 12.7 V | ≈ 100 % |
| 12.4 V | ≈ 75 % |
| 12.2 V | ≈ 50 % |
| 12.0 V | ≈ 25 % |
| ≤ 11.8 V | flat — charge now |

(Typical values for 12 V lead-acid; the label/datasheet of the battery
takes precedence.) Measured right after charging the reading is falsely
high; right after use it is falsely low.

### 5.2 Load check
Connect a known load (e.g. the motor running, or a 12 V lamp drawing
≈ 0.5 A) for a minute and watch the voltage. A healthy charged battery
stays above ≈ 12 V; a voltage that collapses quickly towards 11 V or lower
means discharged or worn out. The firmware cut-off is planned at ≈ 10.5 V
under load — never discharge below that (it damages lead-acid cells).

### 5.3 How to charge it
Use **one** of:

- **A charger for 12 V lead-acid / AGM (SLA)** batteries with a small-battery
  mode. Charge current must be low for a 1.2 Ah battery: ≈ 0.1–0.36 A
  (the label usually says "initial current less than 0.36 A").
  Do not use a car charger without a small-battery mode.
- **A lab bench power supply** in constant-voltage / current-limit mode:
  1. Set voltage first with the outputs open: **14.4–14.7 V** (cyclic use;
     check the label, e.g. "Cycle use 14.4–15.0 V").
  2. Set the current limit to **0.3 A**.
  3. Connect + to +, − to − (check polarity twice).
  4. The supply starts in current limit (0.3 A); voltage rises to the set
     value and the current drops. Charged when the current has fallen to
     ≈ 0.02–0.03 A (typically a few hours from flat).
  5. Disconnect. For long storage on the supply use **13.5–13.8 V**
     (float/standby) instead.

Always: disconnect the battery from Sentinel while charging, charge in a
ventilated place, never short the terminals, stop if the battery gets warm
or swells. Charge it after every test session — lead-acid batteries degrade
if left discharged.
