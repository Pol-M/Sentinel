# Motor + SparkFun TB6612FNG — how it works and how to test it

*Created 2026-12-20. Program: `firmware/src/bench/motor_tester.cpp`,
PlatformIO env `bench_motor`. Library: `firmware/lib/Motor` (driver),
`firmware/lib/MotorEncoder` (encoder). Wiring overview:
`docs/hardware/bench_wiring.md` §3.*

## 1. What each part does

```
 ESP32 (3.3 V logic)          SparkFun TB6612FNG             GM25-370
 ─────────────────            ─────────────────────          ─────────
 GPIO 25  PWM 20 kHz ───────► PWMA  (how hard)       A01 ──► motor +
 GPIO 33  direction ────────► AIN1  ┐ (which way)    A02 ──► motor −
 GPIO 32  direction ────────► AIN2  ┘
 GPIO 23  enable ───────────► STBY  (on / standby)    VM ◄── 12 V (fused)
 3V3 ───────────────────────► VCC   (logic supply)   GND ◄── common GND
 GPIO 18 / 19 ◄──────────────────────────────────────────── encoder A / B
```

- **The ESP32 cannot drive the motor directly**: a GPIO gives a few mA at
  3.3 V, while the motor needs 12 V and up to a few amps. The TB6612FNG is
  an **H-bridge**: four electronic switches (MOSFETs) that connect the motor
  terminals to 12 V or to GND as the ESP32 tells them. The ESP32 only sends
  logic signals.
- **Two supplies on the board**:
  - `VM` = motor power, from the 12 V battery through the fuse. Recommended
    max 13.5 V (15 V absolute): never connect the battery while it is on
    charge (≈ 14.4 V).
  - `VCC` = logic supply, 2.7–5.5 V. Use the ESP32 **3.3 V** so the logic
    levels match the ESP32.
  - The SparkFun board already has filter capacitors on both supplies; a
    100 µF / ≥ 25 V capacitor on `VM` close to the board still helps with
    long battery wires.
- The board has **two channels** (A and B). Sentinel uses **channel A**;
  B (BIN1, BIN2, PWMB, B01, B02) is left unconnected.

## 2. How the ESP32 controls it

Truth table for channel A (TB6612FNG datasheet), with `STBY` high:

| AIN1 | AIN2 | PWMA | Motor |
|---|---|---|---|
| H | L | PWM | **forward**, speed set by the PWM duty |
| L | H | PWM | **reverse**, speed set by the PWM duty |
| H | H | x | **short brake**: both terminals tied together, the motor stops quickly |
| L | L | H | **stop / coast**: outputs off, the motor turns freely |
| x | x | x, `STBY` low | **standby**: everything off (coast) |

- **Direction** = AIN1 / AIN2. **Speed** = the PWM duty on PWMA: the
  bridge switches the 12 V on and off 20 000 times per second, and the duty
  (0–100 %) is the fraction of time it is on. 50 % ≈ half the average
  voltage ≈ roughly half speed (not exactly: friction and load matter).
  20 kHz is above hearing, so the motor does not whine.
- **Coast vs brake**: coast lets the motor spin down by itself; brake
  shorts the motor so its own back-EMF stops it quickly. Neither one
  *holds* the shaft against a load. In Sentinel, holding is the job of the
  pawl, never the motor.
- **STBY** puts the whole chip to sleep. GPIO pins float for a moment when
  the ESP32 resets or is being programmed, so a **10 kΩ resistor from STBY
  to GND** keeps the motor off until the firmware drives STBY high.
- `lib/Motor` does all of this: `drive(+0.3)` = forward 30 %,
  `drive(-0.3)` = reverse 30 %, `coast()`, `brake()`. It never flips the
  direction while the bridge is driving: it sets the duty to 0 first.

## 3. Limits to respect

- **Current**: 1.2 A continuous, 3.2 A peak per channel. A DC motor draws
  its largest current when it is **stalled** (or starting, or reversing
  suddenly), and the GM25-370 stall current at 12 V is not known yet: it may
  be above 1.2 A. So:
  - test with the motor **free** (no wheel, no rope);
  - **do not hold the shaft** to stop it;
  - the tester limits the duty to 60 % and stops if the encoder stops moving
    (§5).
  If needed later, channels A and B can be paralleled (2.4 A) — to be
  decided.
- **Thermal shutdown**: if the chip gets too hot it switches itself off. If
  the motor stops by itself and the board is hot, stop testing.
- The SparkFun board has **no reverse-polarity protection** that we can
  rely on: check `VM` + and − twice before connecting the battery.
- **No current sensing** on this driver: the firmware can only detect a
  stall from the encoder (commanded duty but no counts).

## 4. The encoder

The GM25-370 has a hall encoder on the motor shaft (before the gearbox)
with two outputs, A and B, 90° out of phase. Each edge on A or B is one
**count** (x4 decoding); the order of A and B tells the direction.
`lib/MotorEncoder` counts them with interrupts.

- **Power the encoder from 3.3 V**, never 5 V: its outputs go up to its
  supply voltage and the ESP32 inputs are not 5 V tolerant.
- The number of counts per turn of the **output** shaft (after the gearbox)
  is not known yet (`config.h` `ENC_COUNTS_PER_OUTPUT_REV = 0`). Measure it
  as in §6 C; then the tester also shows output rpm.

## 5. The tester (`bench_motor`)

```
pio run -e bench_motor -t upload -t monitor
```

The motor starts **stopped**. The duty is set with the arrows and only
applied while running.

| Key | Action |
|---|---|
| **←  →** (or **a  d**) | duty towards REVERSE / FORWARD. Crossing 0 stops at 0 first |
| **↑  ↓** (or **w  s**) | step 1, 5 or 10 % |
| **SPACE** | run / stop. A run stops by itself after 10 s |
| **g** | timed run of 2 s at the set duty (repeatable measurement) |
| **x**, **Enter**, **c** | stop (coast) |
| **b** | brake (short the motor). **x** releases it |
| **0** | duty to 0 % |
| **z** | encoder count to 0 |
| **i** | invert the motor direction (if "forward" turns the wrong way) |
| **r** | redraw the screen |

While running, the arrows change the duty live.

Screen:

```
 State:  RUNNING    duty  +30 %   time  3.2 / 10.0 s
   REV -60 % [                    |=========#          ] +60 % FWD   step 5 %
 Encoder: count     12345    speed     4120 counts/s    output ?  (counts/rev not set)
          peak      4180 counts/s (...)    errors 0
          last run: 8210 counts in 2.00 s
```

`errors` counts impossible A/B transitions (missed edges or noise). It
should stay at 0 or very low.

**Bench protections** (bench only, not device thresholds; values in
`config.h`, marked [ASSUMED]): duty ≤ 60 %, each run ≤ 10 s, and a run
stops if the encoder sees **no motion for 500 ms at ≥ 20 % duty**.

## 6. Procedure

**A. Before powering**
1. Wire as in `docs/hardware/bench_wiring.md` §3, everything unpowered.
   Motor free, no wheel.
2. Measure the battery resting voltage (§5 of the wiring guide). Not on
   charge.
3. Plug USB, upload, open the monitor. Only then connect the 12 V
   (motor still stopped: STBY is low).

**B. First run**
4. **→** to +10 %, **SPACE**. If it does not turn, **→** to +15, +20 %…
   Note the **minimum duty at which it starts** (it can stop itself at
   ≥ 20 % with "no encoder counts": then it really is stuck, or the
   encoder is not wired; check the count by turning the shaft by hand).
5. With the motor turning forward, `count` should **go up**. If it goes
   down, swap encoder A/B wires (or note it; the firmware can invert it).
6. Note the real direction of "forward" on the output shaft. **i** swaps it.
7. Try −20 % (reverse): `count` goes down.

**C. Counts per output revolution**
8. Motor stopped (coast, it turns freely by hand). Put a mark on the output
   shaft. **z**, then turn the **output shaft exactly one turn** by hand
   (several turns and divide is more accurate). Read `count`. Write it
   down / put it in `config.h` `ENC_COUNTS_PER_OUTPUT_REV`.

**D. Speed vs duty**
9. For 20, 30, 40, 50, 60 % press **g** (2 s run) and note `peak` counts/s
   (or rpm once counts/rev is set). This gives the speed curve of the
   motor without load.
10. Compare coast (**x**) and brake (**b**) while running: how fast does it
    stop?

**E. Current (optional, with a multimeter)**
11. Multimeter on the 10 A range **in series with the fuse** (`VM` line).
    Note the current at each duty of step 9. Do **not** stall the motor to
    measure stall current with this driver.

Send the numbers (start duty, counts/rev, speed per duty, current) to be
recorded in `config.h` and the overview.

## 7. Troubleshooting

| What you see | Cause / fix |
|---|---|
| Motor never turns, count stays 0 | STBY not connected to GPIO 23, no 12 V on VM, VCC not at 3.3 V, or GND not common |
| "STOPPED: no encoder counts" but the motor turned | Encoder not powered (3.3 V) or A/B not on GPIO 18/19 |
| Count goes down when running forward | A and B swapped: swap them or accept it (firmware sign) |
| `errors` grows quickly | Noisy encoder wires: keep them short and away from the motor wires |
| Motor stops by itself, board hot | Thermal shutdown / over-current: stop, let it cool |
| ESP32 resets when the motor starts | Ground or supply problem: common GND, motor wires separate from logic wires |
| Strange characters like `←[2J` | Monitor without ANSI support: use the VS Code terminal or Windows Terminal |
