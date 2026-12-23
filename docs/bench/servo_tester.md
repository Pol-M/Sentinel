# Servo tester — user guide

*Created 2026-12-06, updated 2026-12-20 (both servos are now positional:
the cam uses a Parallax Standard Servo).
Program: `firmware/src/bench/servo_tester.cpp`, PlatformIO env
`bench_servos`. Replaces the two older one-servo tests (`bench_servo_cam`,
`bench_servo_pawl`), which still build.*

Controls **both servos from one screen** with single keys (no typing
commands, no Enter).

## 0. The two servos

| Servo | Part | Pin | Nominal pulse range (datasheet, to verify) |
|---|---|---|---|
| CAM | Parallax Standard Servo #900-00005 (positional) | GPIO 26 | 0.75–2.25 ms ≈ 0–180° |
| PAWL | DFRobot DF9GMS (positional) | GPIO 27 | 0.5–2.5 ms ≈ 0–180° |

Both are **positional** servos: each pulse width is one angle; the servo
goes there and holds it. The goal of the test is to find, for each servo,
the pulse widths of its **two useful end positions** (MIN / MAX marks) and
to check its travel and speed.

## 1. Wiring

As in `docs/hardware/bench_wiring.md` §2, with both signal wires connected:
servo red → DFR0379 OUT+ (set to **5.0 V**), servo brown/black → common GND
(together with the ESP32 GND), signals → GPIO 26 (CAM) and 27 (PAWL).
ESP32 on USB. Servos **unmounted**, horns free.

## 2. Start it

From `firmware/` (or the PlatformIO terminal in VS Code):

```
pio run -e bench_servos -t upload -t monitor
```

The screen clears and shows the keys and one panel per servo. Both servos
start **OFF** (no pulses); when switched ON they go to 1500 µs (centre).
If the screen looks wrong, press **r**. Exit the monitor with **Ctrl+C**.

## 3. Keys

| Key | Action |
|---|---|
| **TAB** | change the selected servo (CAM ↔ PAWL), highlighted with `>>` |
| **SPACE** | selected servo ON / OFF (OFF = no pulses, limp) |
| **←  →** (or **a  d**) | move by one step. Hold to repeat |
| **↑  ↓** (or **w  s**) | bigger / smaller step: 1, 5, 10, 25, 50, 100 µs |
| number + **Enter** | send exactly that pulse, e.g. `1500` Enter. **ESC** cancels |
| **c** | centre (1500 µs) |
| **n** / **m** | mark this position as MIN / MAX end |
| **,** / **.** | go to the MIN / MAX mark |
| **g** | slow sweep MIN ↔ MAX (10 µs every 30 ms); any key stops. Without marks it uses the `config.h` limits |
| **j** | jump to the other mark in one go (full servo speed) |
| **x** | **ALL servos OFF** |
| **r** | redraw the screen |

Tester range: 500–2600 µs for both servos (`SERVO_US_ABS_MIN/MAX` in `config.h`; MAX widened from 2500 by the owner on 2026-12-21 to reach the MAX end). The `config.h` limits are only
shown, they do not block the keys.

## 4. Reading the screen

```
  >> CAM   Parallax Std   GPIO 26   [ ON ]   1620 us   angle ~ 104 deg
         500 ----------:[======#=====]:------------ 2500
         marks: MIN 1180  MAX 1890 us   travel  710 us ~ 85 deg   (config.h: 1000 - 2000 us)

     PAWL  DF9GMS         GPIO 27   [ off]   1500 us   angle ~  90 deg
         500 ----------:---------o---------:----------- 2500
         marks: MIN ----  MAX ---- us   travel   --    (config.h: 1000 - 2000 us)
```

- `:` = current `config.h` limits, `[` `]` = your marks, `#` = servo
  (`o` when OFF).
- `angle` and `travel ... deg` are **nominal**, from the datasheet mapping
  in `config.h`. Measure the real angle on the horn (protractor or a photo)
  before trusting them.
- Bottom: the `config.h` lines to copy. The marks become `limitMin` /
  `limitMax`.

## 5. Procedure (same for each servo)

**A. Mechanical end points (servo unmounted)**
1. **TAB** to the servo, **SPACE** → ON at 1500 µs.
2. Step 25 µs (**↑**). Hold **←** and watch the servo.
3. When it **stops moving** or starts to **buzz / strain**, it is against its
   internal stop: press **→** until it is quiet. Fine-tune with step 5 µs.
4. **n** → MIN marked.
5. Same with **→** towards the other end, then **m** → MAX marked.
6. Note the real angle between the marks and compare it with `travel`.

**B. Motion**
7. **g** sweeps slowly between the marks: check for smooth motion, no
   jitter. Any key stops.
8. **j** jumps between the marks at full speed. Repeat a few times: check
   that it arrives without overshoot and that the ESP32 does not reset
   (supply sag). If you have a phone with slow motion, film it to estimate
   the time for the full travel (useful for the cam reaction time).

**C. Mounted (later)**
9. With the servo on the mechanism, repeat A in **small steps** (5–10 µs):
   the useful range (cam open / closed ≈ 67° of cam rotation through the
   linkage; pawl engaged / lifted) is narrower than the servo's own range.
   Stop before the mechanism hits its stops — never leave the servo
   straining against them.
10. Copy the `config.h` lines, or send the numbers to be recorded.

## 6. Notes

- A servo held against a stop draws stall current and heats up. Press **x**
  if in doubt.
- Marks are lost on reset: write them down.
- Both servos moving at once (especially with **j**) is the highest current
  peak on the 5 V rail. If the ESP32 resets, check the DFR0379 output, the
  1000 µF capacitor and the separate GND wires.

## 7. Troubleshooting

| What you see | Cause / fix |
|---|---|
| Servo keeps turning round and round | It is a continuous-rotation servo, not a positional one: swap it |
| Servo buzzes at a mark | The mark is past its stop: move back until quiet and re-mark |
| Servo does not go past ≈ 2500 µs | Check the panel. If it shows 2600 µs and the servo does not move further, that is the servo's own electronic limit (its pulse range ends there): the firmware is sending 2600. If the panel never goes above 2500, the board still has the old program: upload again |
| Screen stops updating | Fixed 2026-12-21 (only changed lines are sent now). In a Windows console a click inside the window pauses the output: press ESC / right-click, then **r** |
| Strange characters like `←[2J` | The monitor does not support ANSI codes. Use `pio device monitor` in the VS Code terminal or Windows Terminal |
| Keys do nothing | Another monitor is open, or a line-based monitor is used. Use the command in §2 |
| Arrows do nothing | Use **a / d** and **w / s** |
| Servo shows `[ ON ]` but does not react | No 5 V, GND not common, or signal on the wrong pin (26 = CAM, 27 = PAWL) |
| Servo jitters | Weak or noisy 5 V supply: 1000 µF capacitor, shorter wires |
