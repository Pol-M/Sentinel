# Motor + SparkFun TB6612FNG — how it works and how to test it

*Created 2026-12-20, updated 2026-12-21 (output and motor rpm, gear ratio, keys k / m / e; screen no longer freezes). Program: `firmware/src/bench/motor_tester.cpp`,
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
- **Why the count grows so fast:** the encoder magnet is on the **motor**
  shaft, *before* the gearbox. The motor spins many times for each turn of
  the output shaft, and every motor turn gives several pulses on A and on
  B, each counted 4 times (both edges of both channels):

  `counts per output turn = pulses per motor turn × 4 × gear ratio`

  Example only (the real values of this motor are not known): 11 pulses ×
  4 × 1:20 = 880 counts per output turn; at 300 rpm on the output that is
  880 × 300 / 60 = 4400 counts/s. This high resolution is good: it lets the
  firmware measure small rope movements.
- **From counts to rpm** (two calibration numbers, both in `config.h`):

  | Speed | Formula | Calibration number |
  |---|---|---|
  | output shaft | counts/s × 60 / counts per **output** turn | `ENC_COUNTS_PER_OUTPUT_REV` = **923** (measured 920 and 925 by hand, 2026-12-21) |
  | motor shaft | counts/s × 60 / counts per **motor** turn | `ENC_COUNTS_PER_MOTOR_REV` = 4 × encoder PPR — **unknown yet** |
  | gear ratio | counts per output turn / counts per motor turn | follows from the two above |

- **Important:** there is only **one** encoder, on the motor shaft. The
  motor rpm and the output rpm are the *same measurement* divided by two
  different numbers, so the gear ratio cannot come out of a speed
  comparison: it comes from the two calibrations. To know the gear ratio we
  need the counts per **motor** turn, which is fixed by the encoder:
  - from the **label / datasheet**: the encoder PPR (pulses per motor turn
    on one channel). Type it with `N e` (e.g. `11 e`);
  - or **measure it**: turn the encoder **magnet disc** at the back of the
    motor N full turns by hand (`z`, turn, `N m`). The disc is small, so
    mark it with a pen.
- Hint, not a measurement: these encoders often have 11 PPR
  (44 counts per motor turn). With 923 counts per output turn that would
  give a gearbox of ≈ 1 : 21.0. Confirm with `e` / `m` before using it.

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
| *N* **k** | counts per **output** turn: after **z** and *N* hand turns of the output shaft, type *N* then **k** (**k** alone = 1 turn) |
| *N* **m** | counts per **motor** turn: after **z** and *N* hand turns of the encoder magnet disc, type *N* then **m** |
| *N* **e** | counts per motor turn from the encoder **PPR** on the label: type the PPR then **e** (e.g. `11 e` → 44) |
| **r** | redraw the screen |

While running, the arrows change the duty live.

Screen:

```
 State:  RUNNING    duty  +30 %   time  3.2 / 10.0 s
   REV -60 % [                    |=========#          ] +60 % FWD   step 5 %

 Encoder count     12345   =     13.37 output turns   =     280.6 motor turns     errors 0

 Speed               counts/s     OUTPUT rpm    MOTOR rpm
   now           4120        267.8         5618.2
   1 s avg       4098        266.4         5588.2
   peak          4180        271.7         5700.0
   run avg       4105        266.8         5597.7
            last run (2.00 s, 8210 counts)

 Counts per OUTPUT turn:   923.0  (config.h)
 Counts per MOTOR  turn:    44.0  (typed: 11 PPR x 4)
 Gear ratio: 1 : 20.98   (21.0 motor turns per output turn; encoder 11.00 PPR)
```
(Numbers are only an example; 11 PPR is not confirmed.)

- `now` = speed over the last 0.1 s (jumpy), `1 s avg` = over the last
  second (use this one to read the speed), `peak` = highest of the run,
  `run avg` = whole last run (includes the start-up, so a bit lower).
- `?` = that calibration number is not set yet.
- Negative rpm = reverse.
- `errors` counts impossible A/B transitions (missed edges or noise). It
  should stay at 0 or very low.
- Values set with **k / m / e** are lost on reset; the panel then shows
  the `config.h` lines to copy.
- The screen updates 4 times per second and only re-sends the lines that
  changed; every 3 s it re-sends all lines in case the terminal missed
  something. **r** clears and redraws everything.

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

**C. Counts per output revolution (needed for rpm)**
8. Motor stopped (**x**: coast, it turns freely by hand). Put a tape flag
   or pen mark on the output shaft and a reference mark on the frame.
9. **z**, then turn the **output shaft** by hand **5 full turns** (more
   turns = smaller error from not stopping exactly on the mark).
10. Type `5`, then **k**. The panel shows the counts per output rev and the
    `config.h` line; rpm appears everywhere. Repeat once to check (values
    should agree within ≈ 1 %).
11. Send the value (or copy the line into `config.h`), so it stays after a
    reset. Measured with **k** it is lost on reset.
    *Done 2026-12-21: 920 and 925 → 923 in `config.h`.*
11b. **Counts per motor turn** (for motor rpm and the gear ratio): read the
    PPR on the encoder board / seller page and type `PPR e`, **or** **z**,
    turn the encoder magnet disc 5 turns by hand, `5 m`. Ideally do both:
    they must agree (m ≈ 4 × PPR).
12. **Cross-check with a real rotation:** **z**, run forward at 30 % with
    SPACE and stop after a few seconds; count the turns of the flag by eye
    (or film it) and compare with `output turns`. Or run **g** (2 s) and
    film the flag: turns in the video ÷ 2 s × 60 = rpm.

**D. Speed vs duty**
13. For 20, 30, 40, 50, 60 % press **SPACE**, wait ≈ 2 s until it is
    steady, read the **1 s avg rpm**, press **x**. This gives the speed
    curve of the motor without load.
14. Compare coast (**x**) and brake (**b**) while running: how fast does it
    stop?

**E. Current (optional, with a multimeter)**
15. Multimeter on the 10 A range **in series with the fuse** (`VM` line).
    Note the current at each duty of step 13. Do **not** stall the motor to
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
| Screen stops updating | Fixed 2026-12-21 (the old version re-sent the whole screen too often for 115200 baud). If it still happens: in a Windows console, clicking inside the window starts a text selection that **pauses the output** — press ESC or right-click; press **r** to redraw |
| Strange characters like `←[2J` | Monitor without ANSI support: use the VS Code terminal or Windows Terminal |
