# bench_system — servos and motor at the same time

*Created 2026-12-24. Program: `firmware/src/bench/system_tester.cpp`
(env `bench_system`). Wiring and power protection:
`docs/hardware/bench_wiring.md` §4, §6 and §7.*

## 1. What it is for

The servo and motor testers check each actuator alone. This one runs
**everything together** to answer one question: *can the power supply run
both servos and the motor at the same time?* It shows:

- the **battery voltage**, its estimated charge, and the **lowest voltage
  during a run** (the sag caused by the load);
- the **reason for the last reset** and a counter of **brown-outs** (the
  ESP32 resets itself when its supply dips; the counter survives the reset);
- the motor encoder and output rpm (the motor really turned);
- the **longest loop time** (if the program got blocked).

It uses the main program's hardware layer (`src/app/Hardware`), so the
servos move only between the positions in `config.h` (`PAWL_US_*`,
`CAM_US_*`), the same as in the main program.

## 2. Start it

```
cd firmware
pio run -e bench_system -t upload -t monitor
```

Exit the monitor with `Ctrl+C`. All keys act at once (no Enter).

Before the first run:
1. Motor without wheel or rope, servo horns free (or on the mechanism
   without rope). The servo positions in `config.h` are still
   placeholders (1000 / 2000 µs): if a servo is mounted, put the measured
   positions in first (`bench_servos`).
2. Wire the fuse(s), the capacitors and the battery divider as in
   `bench_wiring.md` §6–§7.

## 3. Keys

| Key | Action |
|---|---|
| `q` | Cam: open ↔ closed |
| `w` | Pawl: lifted ↔ engaged |
| `j` | Both servos jump at the same time |
| `c` | Servo **cycling** on/off: both jump every period |
| `[` / `]` | Cycling period −/+ 100 ms (200–3000 ms, default 600 ms) |
| `←` `→` (or `↓` `↑`) | Motor duty −/+ 5 % (max 60 %; crossing 0 stops at 0) |
| `o` | Duty to 0 |
| `SPACE` | Motor run / stop (stops by itself after 10 s) |
| `s` | **STRESS**: motor at the set duty **and** servos cycling, 10 s |
| `x` / `Enter` | Stop everything (motor off, servos hold their position) |
| `m` | Clear min/max battery voltage and loop time |
| `z` | Clear the reset counters |
| number + `v` | Battery calibration: type the multimeter voltage, e.g. `12.48 v` |
| `r` | Redraw the screen |

Bench protections (same as `bench_motor`): duty ≤ 60 %, every run ≤ 10 s,
and the motor stops if the encoder sees no motion for 500 ms at ≥ 20 %
duty ("NO ENCODER MOTION").

## 4. The screen

```
 Last reset: power-on    resets since power-on 0, brown-outs 0

 BATTERY  12.61 V   ~ 97 %    now 12.60 V   min 12.21 V   max 12.64 V   (gain 1.0000)
   last run: 12.62 V before -> lowest 12.21 V  (sag 0.41 V)

 Cam    OPEN    (2000 us)      Pawl  ENGAGED  (1000 us)
   cycling ON    period  600 ms   jumps 17

 Motor  STRESS fwd  40 %    6.3 s left
   encoder     51234   output   112.4 rpm   errors 0

 Loop time max 2210 us   (a large value = something blocked the program)
```

- **BATTERY**: the big number is smoothed (1 s). `now` is the last reading,
  `min`/`max` since the run started (or since `m`). The percentage comes
  from the **resting** voltage table, so it reads low while the motor runs
  and recovers when it stops: read it with everything stopped.
- **sag** = voltage before the run − lowest voltage during it. It shows
  how hard the load pulls the battery down.
- **Last reset / brown-outs**: after uploading it says "software". If it
  ever says **BROWN-OUT**, the ESP32 supply dipped below ≈ 2.5–2.8 V and
  the chip restarted.

## 5. Test procedure

1. **Battery calibration (once).** Everything stopped. Measure the battery
   with the multimeter (DC 20 V), type the value and `v` (e.g. `12.48 v`).
   Copy the line shown into `config.h` (`BATT_CAL_GAIN`).
2. **Servos alone.** `c` (cycling), try `[` down to 200 ms. Watch the
   battery `min` and that nothing resets. `c` again to stop.
3. **Motor alone.** `→` to 30 %, `SPACE`. Note the sag. Repeat at 60 %.
4. **Stress.** Duty at 60 %, cycling period 300 ms, `s`. During the 10 s
   watch: motor rpm steady, servos keep jumping, no reset, sag.
5. Write down for each step: battery before, lowest, brown-outs yes/no.

**What "capable" looks like:** no reset, servos keep moving, motor rpm
does not drop when the servos jump, battery stays above ≈ 11.5 V under
load (a healthy, charged battery). Typical problems:

| What you see | Likely cause | What to do |
|---|---|---|
| Brown-out counter goes up / board restarts when the servos jump | servo current peaks pull the shared 5 V rail down | 1000 µF at the servos, separate wires from the buck to ESP32 and servos, or a **second buck** for the servos (`bench_wiring.md` §7) |
| Servos twitch or stop while the motor starts | battery or wiring too weak: 12 V dips, buck drops out | 470 µF at the buck input, thicker/shorter power wires, charge the battery |
| Battery drops below ≈ 11 V under load | battery flat or worn | charge it (`bench_wiring.md` §5.3), test again |
| Motor stops: "NO ENCODER MOTION" | stalled, encoder unplugged, or TB6612 thermal shutdown | check wiring; feel the TB6612 |
| Fuse blows | short circuit or motor stall above the fuse rating | find the short first; then the motor's stall current |
| `BATTERY no reading` | divider not connected, or ESP32 on USB only | §6 of `bench_wiring.md` |
| Battery voltage clearly wrong | resistor values swapped / wrong, not calibrated | check the divider with the multimeter, then step 1 |

**USB and brown-outs.** With the ESP32 on USB (needed for the monitor) it
does not use the buck, so a brown-out of the ESP32 cannot show up in that
setup; the servos and motor still load the battery and the buck, and the
sag is real. To test the real power path, power the ESP32 from the buck
and use a USB cable with the 5 V wire cut (or a USB isolator), so the
monitor still works (`bench_wiring.md` rule 0.3).

## 6. Battery percentage: how it is computed

`lib/Battery` (pure C++, tested on the PC):

```
V_pin  = analogReadMilliVolts(GPIO 35), average of 16 readings
V_bat  = V_pin × (47 k + 10 k) / 10 k × BATT_CAL_GAIN      (= V_pin × 5.7)
%      = linear interpolation in BATT_SOC_TABLE (config.h):
         11.8 V → 0 %   12.0 → 25 %   12.2 → 50 %   12.4 → 75 %   12.7 → 100 %
```

The table is the typical resting voltage of a 12 V lead-acid / AGM battery
(`bench_wiring.md` §5.1). It is **an estimate for display**. The main
program shows the same line on its panel. What the device must do at low
battery (block CLIMB, warn, the voltage thresholds) is still **[OPEN]**
(`FIRMWARE_LOGIC.md` §4.8).
