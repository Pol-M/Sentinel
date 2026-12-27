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
4. **Fuse** (3 A) right after the battery + terminal, then a switch. Full
   protection layout (fuses, capacitors, relay): §7.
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
- Both servos and the motor at the same time, with the battery voltage:
  `pio run -e bench_system -t upload -t monitor` (guide
  `docs/bench/system_tester.md`). Battery divider: §6. Fuses and
  capacitors: §7.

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

## 6. Battery voltage sensor (divider on GPIO 35)

The ESP32 can measure at most ≈ 3.1 V on a pin, and the battery is
11–14.7 V. Two resistors in series divide the voltage by 5.7, so the pin
sees ≈ 2.0–2.6 V.

```
battery + (after fuse F1 and the switch)
      │
     [47 kΩ]   R_top
      │
      ├───────────────► ESP32 GPIO 35      V_pin = V_bat × 10 / 57
      │        │
     [10 kΩ]  ═╪═ 100 nF ceramic (from GPIO 35 to GND: smooths the reading)
      │        │
GND ──┴────────┴──────► ESP32 GND  (common ground)
```

| Battery | at GPIO 35 |
|---|---|
| 11.0 V | 1.93 V |
| 12.8 V (full, resting) | 2.25 V |
| 14.7 V (on charge, max) | 2.58 V |

How to build it (breadboard is fine):
1. Put the 47 kΩ (yellow-violet-orange) and the 10 kΩ (brown-black-orange)
   in series. The joint between them is the measuring point.
2. Free end of the **10 kΩ → GND**. Free end of the **47 kΩ → battery +**,
   taken after the fuse and the switch (then the divider draws nothing
   when the switch is off; it draws only 0.22 mA when on).
3. Optional but recommended: a 100 nF ceramic from the joint to GND.
4. **Before connecting the joint to the ESP32**, measure the joint with the
   multimeter: it must be ≈ battery ÷ 5.7 (≈ 2.2 V). If you read ≈ 10 V
   the resistors are swapped: **that would destroy the pin**. Never more
   than 3.3 V on GPIO 35.
5. Connect the joint to GPIO 35 (silkscreen may read "35" or "25" on some
   boards, see `pinout.md`).
6. Calibrate once with `bench_system` (`12.48 v` with the multimeter value)
   and copy `BATT_CAL_GAIN` into `config.h`.

The firmware (`lib/Battery`, `src/app/Hardware`) converts the reading to
volts and an estimated percentage. Guide: `docs/bench/system_tester.md` §6.

## 7. Protection: fuses, switch, relay, capacitors

A fuse protects the **wires and the battery** against a short circuit (a
lead-acid battery can give tens of amperes and set wires on fire). It
does not protect the motor driver: the TB6612FNG protects itself with its
thermal shutdown. Values below are **proposals [ASSUMED]**, sized from the
datasheet currents; the motor stall current is still to be measured
(lab supply with current limit).

### 7.1 Where things go

```
battery + ─[F1 3 A]─[SWITCH]─┬─[F2 2 A]──────────────► TB6612 VM ─┬─ C2 100 µF/25 V ─ GND
                             │                                      (close to the module)
                             ├─[F3 2 A]─┬─ C3 470 µF/25 V ─ GND
                             │          └► DFR0379 IN+ ─► OUT+ 5 V ─┬─► servos (+) ─ C1 1000 µF/16 V ─ GND
                             │                                       └─► ESP32 5V pin (only without USB)
                             └─[47 k]─┬─[10 k]─ GND
                                      └─► GPIO 35  (+ 100 nF to GND)
battery − ─────────────────────────► common GND (star point)
```

| Part | Value | Where | Why |
|---|---|---|---|
| **F1 main fuse** | **3 A** (slow, "T"; or a 3 A blade fuse) | right at battery +, within a few cm | protects everything against a short; the whole system draws < 3 A |
| **Main switch** | ≥ 5 A DC | after F1 | turns everything off without unplugging |
| F2 motor fuse | 2 A slow | between switch and TB6612 VM | driver: 1.2 A continuous / 3.2 A peak; slow so the start-up peak does not blow it |
| F3 buck fuse | 2 A slow | between switch and DFR0379 IN+ | buck input at full 5 V load ≈ 1.1 A (2 servos + ESP32 ≈ 2.2 A at 5 V) |

**Minimum for the bench today:** F1 + the switch. F2/F3 are recommended
before the device is closed in a box. Fuse holders: inline blade holders
(car type) or 5×20 mm glass fuse holders both work.

### 7.2 Capacitors

Electrolytics have a polarity: the stripe is **−** (to GND). Reversed, they
can burst. Voltage rating: at least 16 V on 5 V, at least 25 V on 12 V.

| | Value | Where | Why |
|---|---|---|---|
| **C1** | **1000 µF / 16 V** | across servo + and − near the servo connectors | servos draw short current peaks (up to ≈ 1 A each when starting); without it the 5 V rail dips and the ESP32 can reset (brown-out) |
| **C2** | **100 µF / 25 V** | TB6612 VM to GND, close to the module | the motor's PWM current peaks; the SparkFun board has only small capacitors |
| C3 | 220–470 µF / 25 V | DFR0379 IN+ to IN− | when the motor starts, the 12 V dips; this keeps the buck input stable |
| C4 | 100 nF ceramic | GPIO 35 to GND | steadier battery reading |
| C5 | 100 µF / 16 V | ESP32 5V pin to GND | only if brown-outs still appear |

### 7.3 Relay?

**Not needed for the bench test.** The motor is already off during reset
and boot: the 10 kΩ from GPIO 23 (STBY) to GND keeps the TB6612 in standby
until the program starts. A relay would be a **second, independent way to
cut the motor power** (e.g. emergency stop, or the ESP32 hangs). Whether
the final device has one is a design decision **[OPEN]**. If one is
added: a relay module with a transistor driver and flyback diode, contacts
≥ 5 A DC, **normally open** (no power on the coil = motor disconnected),
in the motor branch between F2 and VM; check that the module switches
with a 3.3 V input (many 5 V modules need 5 V logic).

### 7.4 Reverse polarity

The simplest protection is a **polarised connector** (XT60, Anderson) on
the battery so it cannot be plugged the wrong way. A series diode
(1N5408) also works but loses ≈ 0.9 V and heats up at motor current; if
one is used, take the battery divider from the battery side of it.
