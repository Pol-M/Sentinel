# Sentinel main program v0.1 — user guide

*Created 2026-12-21. Program: `firmware/src/main.cpp` (PlatformIO env
`sentinel`). Logic: `firmware/lib/Logic/Controller.*`. Settings:
`firmware/include/config.h`.*

> **What this version is.** A first, deliberately simple version of the
> final program, to try the logic and the cam control loop on the bench.
> The **load cell is simulated** (you set the "climber's tension" with the
> keyboard) and the **keyboard replaces the future buttons**. It is **not**
> a safety function and must not hold a person or a real load.

---

## 1. What the program does, in short

| You press | Mode | Pawl | Cam | Motor |
|---|---|---|---|---|
| (power on) | **IDLE** | engaged (locked) | closed | off |
| **u** (up) | **CLIMB** | lifted | open | free (off, turns freely) |
| — rope pulled out a bit | **FEED** | lifted | open | pays out **5 output turns**, then back to CLIMB |
| **l** (lower) | **LOWER** | engaged | closed, then **opens a little under PID control** of the tension | off |
| **f** (fall) | **FALL** | engaged | closed | off |
| **r** (resume) | **CLIMB** again | lifted | open | free |
| **x** / SPACE | **IDLE** | engaged | closed | off |
| — feed problem | **FAULT** | engaged | closed | off — only **x** clears it |

```
                 x (STOP) from any mode
        ┌───────────────────────────────────────────┐
        ▼                                           │
     IDLE ──u──► CLIMB ──rope pulled out──► FEED ───┤
        │          ▲  ◄────── 5 turns done ───┘     │
        │          │                                │
        │          r (resume)          feed error ──► FAULT ──x──► IDLE
        │          │
        │        FALL ◄──f── (CLIMB, FEED, LOWER, IDLE)
        │                                      
        └──l──► LOWER ◄──l── (CLIMB, FEED, FALL)
                  │ u
                  ▼
                CLIMB
```

Rules worth knowing:
- After a **FALL**, **u** is refused: use **r** (resume). This makes
  resuming a deliberate action.
- **FAULT** accepts only **x** (STOP → IDLE). Fall and lower are refused.
- **x** works in every mode and always ends in IDLE (everything locked).

## 2. Before the first run

1. **Servo positions — important.** `config.h` has *placeholder* pulse
   widths:
   ```
   PAWL_US_ENGAGED = 1000   PAWL_US_LIFTED = 2000
   CAM_US_CLOSED   = 1000   CAM_US_OPEN    = 2000
   ```
   They are not your servos' real positions. Measure the real ones with
   `bench_servos` (mark the two useful ends of each servo on the
   mechanism) and write them here. Which end is "engaged" / "closed"
   depends on how each servo is mounted: the numbers can go either way
   (e.g. `CAM_US_CLOSED = 1900`, `CAM_US_OPEN = 1150` is fine). The program
   **never** sends a pulse outside these two values. With the servos
   unmounted the placeholders are harmless.
2. **Motor direction.** In this program **+ duty = pay out rope** and the
   encoder must count **up** while paying out. In `bench_motor`, check
   that running "forward" makes `count` go up. If not, set
   `MOTOR_INVERTED = true` in `config.h` (or swap the encoder A/B wires).
   If it is wrong, the program notices and goes to FAULT ("encoder counts
   DOWN while feeding").
3. **Wiring** as in `docs/hardware/bench_wiring.md` §4 (everything
   together): both servos, motor + driver + encoder, common GND, 12 V not
   on charge. Motor without rope at first.
4. Upload and open the monitor (from `firmware/`):
   ```
   pio run -e sentinel -t upload -t monitor
   ```
   At start-up the pawl goes to *engaged*, the cam to *closed*, and the
   motor stays off. Exit the monitor with **Ctrl+C**.

## 3. The screen

```
 MODE:   LOWER
 LOWER: pawl engaged, cam closed, motor off; cam PID starts.

 Pawl   ENGAGED   0.00   (1000 us)
 Cam    PARTLY    0.19   (1190 us)   closed [========:-------------------------------] open
 Motor  off (free / coasting)

 Encoder      4694 counts  =     5.09 output turns    errors 0

 Tension  301.2 N   0 [-----------#-----------------------------] 1000 N   (# tension, | setpoint)
   simulated load   700 N  (drift  +4.1 N)   noise ON    setpoint   300 N

 Cam PID (LOWER)  ACTIVE     Kp 0.00300   Ki 0.00400   Kd 0.00000
   P  +0.004   I  +0.770   D  +0.000   ->  u 0.774  ->  cam 0.19 (max 0.25)

 Typed: -
 > Kp = 0.00300
```

| Line | Meaning |
|---|---|
| MODE + message | current mode and the last thing that happened (why a key was refused, why a fault happened) |
| Pawl / Cam | position as a fraction (0 = engaged/closed, 1 = lifted/open) and the pulse sent. The cam bar shows `:` at the maximum LOWER opening |
| Motor | `PAY OUT 30 %` while feeding, otherwise off |
| Encoder | count and output turns (923 counts per output turn). In CLIMB: rope pulled out since the last rest point and the trigger; in FEED: progress x / 5 turns |
| Tension | the simulated load-cell reading, a bar with `#` = tension and `|` = setpoint, the simulated load and drift, noise on/off |
| Cam PID | state (off / settling / ACTIVE), gains, the three terms P I D, the controller output `u` (0..1) and the resulting cam opening |
| Typed | the number you are typing for a tuning key |
| `>` | the console's last message |

The panel refreshes 4 times per second (immediately after a key).

## 4. Keys

**Commands** (later these become the wired buttons):

| Key | Action |
|---|---|
| **u** | CLIMB (go up) |
| **l** | LOWER (descend) |
| **f** | simulate a FALL |
| **r** | RESUME after a fall → CLIMB |
| **x** or **SPACE** | STOP → IDLE |

**Simulated tension:**

| Key | Action |
|---|---|
| **↑ / ↓** | simulated load +50 / −50 N |
| **→ / ←** | simulated load +10 / −10 N |
| *N* **w** | set the load to *N* newtons, e.g. `700 w` |
| **n** | noise and slow drift on / off |

**PID tuning** — type the number, then the letter (the number appears in
`Typed:`; **Backspace** corrects it, **ESC** cancels it):

| Key | Action | Example |
|---|---|---|
| *N* **p** | Kp | `0.004 p` |
| *N* **i** | Ki | `0.002 i` |
| *N* **d** | Kd | `0.0005 d` |
| *N* **t** | tension setpoint (N) | `300 t` |

**Display:** **g** = graph mode (CSV, §8), **?** (or Ctrl+L) = redraw.

Gains, setpoint and load changed from the keyboard are **lost on reset**;
write the good ones into `config.h` (`LOWER_PID_KP/KI/KD`,
`LOWER_SETPOINT_N`).

## 5. Walk-through on the bench

**A. Climbing and feeding**
1. Start: IDLE. Press **u** → CLIMB: the pawl lifts, the cam opens, the
   motor turns freely.
2. Turn the output shaft by hand a little in the **pay-out** direction (as
   if the climber pulled rope). The line *rope pulled out since rest*
   counts up. At 46 counts (~1/20 turn, ~18°) the program switches to
   **FEED** and the motor pays out **5 output turns** at 30 % duty, then
   stops and goes back to CLIMB.
3. Turning the shaft the other way (rope taken back) does nothing; the next
   feed starts after 46 counts of new pay-out from the lowest point.

**B. Fall and resume**
4. In CLIMB (or even during a feed) press **f** → FALL: the pawl engages,
   the cam closes, the motor stops at once.
5. Press **u**: refused ("After a FALL use RESUME"). Press **r** → CLIMB.

**C. Lowering with the cam control**
6. Set a load bigger than the setpoint, e.g. `700 w` (setpoint 300 N).
7. Press **l** → LOWER: pawl engaged, cam closed, motor off. After 0.3 s
   (servos closing) the PID becomes **ACTIVE**: the tension is above the
   setpoint, so the cam opens a little; in the simulation the tension
   drops; the cam settles where the tension is ≈ 300 N.
8. Change the load with **↑ / ↓**: more load → the cam opens more; less
   load → it closes. Below the setpoint (e.g. `200 w`) the cam closes
   completely.
9. **f** during LOWER → FALL (everything closes). **u** → CLIMB.

**D. Fault**
10. In CLIMB with the motor *disconnected* (or the wheel held), pull the
    shaft to trigger a feed: no encoder progress for 0.5 s → **FAULT**.
    Only **x** gets out (→ IDLE).

## 6. How the simulated load cell works

Until the HX711 is fitted, `lib/TensionSim` invents the tension:

- **load** = what the climber would put on the rope; you set it with the
  keys. With noise on it also drifts slowly (±30 N max).
- In **LOWER** the cam is the only thing holding the rope in this model:
  `target tension = load × (1 − 3 × cam opening)`. Opening the cam lets
  rope slip, so the tension falls. (Cam opening is a fraction of the full
  travel; at the LOWER maximum, 0.25, the tension can drop to 25 % of the
  load.)
- In the other modes the tension is just the load.
- The tension follows the target with a delay (time constant 0.3 s), and
  the reading has ±5 N of noise.

This is **not a physical model of Sentinel**: it only reacts in the right
direction, so the control loop can be seen working. Gains tuned on it will
have to be tuned again with the real load cell and rope. All its numbers
are in `config.h` (`SIM_*`).

## 7. The cam PID, and how to tune it

**What it does** (only in LOWER, every 20 ms):

```
error e = tension − setpoint            (positive = too much tension)
u = Kp·e + Ki·∫e dt + Kd·de/dt          u limited to 0 … 1
cam opening = u × 0.25                  (0.25 = CAM_LOWER_MAX_OPEN)
```

So too much tension → `u` grows → the cam opens; too little → the cam
closes. `u = 0` is closed, `u = 1` is the maximum opening allowed in LOWER.

| Term | Effect | Too small | Too big |
|---|---|---|---|
| **P** (Kp, 1/N) | reacts to the error now | slow, and it never quite reaches the setpoint | overshoot, oscillation |
| **I** (Ki, 1/(N·s)) | removes the remaining error over time | stays off the setpoint | slow oscillation, big overshoot |
| **D** (Kd, s/N) | brakes fast changes, damps overshoot | — | amplifies noise: cam jitters |

Units example: Kp = 0.003 → 100 N of error gives u = 0.3 → cam opening
0.075 of its travel.

Built-in protections: the integral stops growing while the output is at a
limit (anti-windup); the derivative uses the tension only (no kick when
you change the setpoint) and is filtered; changing Ki while running does
not make the cam jump.

**Tuning procedure** (the classic manual method):
1. **n** (noise off), `0 i`, `0 d`, `0.001 p`. `700 w`, `300 t`.
2. **l** (LOWER). Watch the tension: with P only it settles *above* 300 N
   (a P controller always leaves some error).
3. Raise Kp (`0.002 p`, `0.004 p`, …), each time **x**, **l** again (or
   step the load with ↑/↓) and watch. Stop when it starts to overshoot or
   oscillate; then go back to about half of that Kp.
4. Add Ki (`0.001 i`, `0.002 i`, …) until the tension reaches 300 N in a
   few seconds without large overshoot.
5. Only if it still overshoots: a small Kd (`0.0002 d`). Then **n** (noise
   on): if the cam starts to jitter, reduce Kd.
6. Test disturbances: ↑ / ↓ while ACTIVE. A good tuning comes back to the
   setpoint quickly and smoothly.
7. Copy the gains into `config.h`.

Starting values in `config.h`: Kp 0.003, Ki 0.004, Kd 0. In a PC
simulation of this model they bring 700 N to 300 N in about 4 s without
overshoot.

## 8. Graph mode (to plot the control loop)

Press **g**: the panel is replaced by one CSV line per control step (50 per
second). Keys keep working; messages appear as lines starting with `#`.
Press **g** again to return to the panel.

```
t_ms,mode,tension_N,setpoint_N,load_N,u,P,I,D,cam_open,pawl_lift,motor_duty,enc_count
10020,LOWER,701.3,300.0,700.0,0.0000,0.0000,0.0000,0.0000,0.0000,0.00,0.00,4694
```

To save it to a file, open the monitor with the log filter (from
`firmware/`):
```
pio device monitor -e sentinel -f esp32_exception_decoder -f log2file
```
A `platformio-device-monitor-….log` file is written in the folder. Keep
only the CSV lines and open it in Excel (Data → From Text/CSV) or Python
to plot `tension_N` against `setpoint_N` and `cam_open` over `t_ms`. These
plots are also useful for the thesis.

## 9. Settings (`config.h`)

| Setting | Value | Meaning |
|---|---|---|
| `PAWL_US_ENGAGED` / `PAWL_US_LIFTED` | 1000 / 2000 | **placeholders** — set from the bench |
| `CAM_US_CLOSED` / `CAM_US_OPEN` | 1000 / 2000 | **placeholders** — set from the bench |
| `MOTOR_INVERTED` | false | true if + duty makes the encoder count down |
| `CONTROL_PERIOD_MS` | 20 | control loop 50 Hz |
| `FEED_TRIGGER_COUNTS` | 46 | rope pulled out (counts) that starts a feed (~18° of output) |
| `FEED_TURNS` | 5 | output turns per feed |
| `FEED_DUTY_PCT` | 30 | motor duty while feeding |
| `FEED_TIMEOUT_MS` | 8000 | a feed must finish in this time, else FAULT |
| `FEED_STALL_MS` | 500 | no encoder progress for this long while feeding → FAULT |
| `LOWER_SETTLE_MS` | 300 | LOWER: servos close before the PID starts |
| `CAM_LOWER_MAX_OPEN` | 0.25 | LOWER: max cam opening (fraction of travel) |
| `LOWER_SETPOINT_N` | 300 | LOWER: target tension (simulation) |
| `LOWER_PID_KP/KI/KD` | 0.003 / 0.004 / 0 | starting gains |
| `SIM_*` | — | simulated load cell (§6) |

All of them are **[ASSUMED]** working values for the bench, not validated
thresholds.

## 10. How the program is organised (for development)

```
main.cpp ── every 20 ms ──►  read inputs  ──►  Controller.update()  ──►  Hardware.apply()
                             (encoder,          (lib/Logic: decides       (src/app: pulses,
                              tension)           the mode and outputs)     duty)
                                   ▲                                         │
Console (src/console) ── keys ─────┴── commands / tuning        panel / CSV ◄┘
```

- **`lib/Logic` decides, `src/app` acts, `src/console` talks.**
- `lib/Logic`, `lib/Pid`, `lib/TensionSim` are plain C++ without Arduino:
  they can be compiled and tested on the PC (this was done to check the
  logic before the first upload).
- The controller works with fractions (pawl 0..1, cam 0..1, motor −1..1);
  only `Hardware` knows the pulse widths and pins.
- Next steps plug in without changing the logic: the real load cell
  replaces `TensionSim` in `main.cpp`; wired buttons produce the same
  commands as the keys.

## 11. Known limitations of v0.1

- **LOWER keeps the pawl engaged**, as requested. With the pawl down, the
  ratchet blocks the pay-out direction, so on the real mechanism no rope
  can run out through the wheel: the cam movement is shown but no real
  lowering happens. The agreed design (`docs/FIRMWARE_LOGIC.md` §4.6) lifts
  the pawl during LOWER after un-loading it; that will be a later version.
- Tension is simulated; no fall *detection* yet (the fall is a key).
- No buttons, LEDs, watchdog or data logging to memory.
- The battery line on the panel (voltage, estimated %) is display only:
  nothing is blocked at low battery yet. It needs the divider on GPIO 35
  (`docs/hardware/bench_wiring.md` §6); without it the panel says "no reading".
- Servo positions are placeholders until measured.

## 12. Troubleshooting

| What you see | Cause / fix |
|---|---|
| Servos go to strange positions at start-up | Placeholder positions in `config.h` (§2.1): measure and set them |
| FAULT "encoder counts DOWN while feeding" | Motor direction vs. encoder: `MOTOR_INVERTED = true` (§2.2) |
| FAULT "no encoder progress while feeding" | Motor not powered (12 V, STBY), wheel blocked, or encoder not connected |
| FEED never starts in CLIMB | Turn the shaft in the pay-out direction (count must go up); the trigger is 46 counts |
| Cam does not move in LOWER | Tension below the setpoint (cam stays closed): raise the load (`700 w`) |
| Cam oscillates in LOWER | Gains too high: reduce Kp, then Ki; reduce Kd if it jitters with noise on |
| Typed keys appear twice / panel broken | Use the `sentinel` env monitor (echo off) and press **?** |
| Screen frozen | Windows console paused by a click: ESC / right-click, then **?** |
