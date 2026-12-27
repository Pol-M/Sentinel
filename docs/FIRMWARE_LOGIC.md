# Sentinel — Firmware logic (design document)

*Started 2026-12-03. Living document: the agreed behaviour of the main
firmware. Every answer from the owner is recorded in §10 with its date.
Tags: **[DECIDED]** owner chose it, **[PROPOSED]** suggestion not yet
confirmed, **[OPEN]** question pending. No number in this file is a
validated safety threshold.*

Sources: `SENTINEL_PROJECT_OVERVIEW.md`, thesis chapter 02 (functional
requirements).

---

## 1. What the program has to achieve (from the thesis requirements)

1. **Climbing mode** — take in rope as the climber ascends so slack stays
   small, without blocking the rope when the climber needs some, and
   **arrest falls**. A fall must be distinguished from clipping, resting on
   the rope or quick moves, using tension + rope-movement data. (FR §2.1)
2. **Post-fall** — after a fall is held, detect that the climber is back
   on the wall and **resume automatically**; also resumable from a remote
   button. (FR §2.2)
3. **Rappel / lower mode** — controlled descent while a remote button is
   **held down**; another remote button **pulls rope in**. Modes switched
   from a **wireless remote**. (FR §2.3)
4. **Battery** — level always visible; low at start-up → climbing mode not
   allowed; low during a session → only rappel allowed, with a clear
   **sound** warning. (FR §2.4)
5. **Fail-safe** — power loss or software fault ⇒ rope locked
   mechanically; manual lever for descent without power. (FR §2.5)
6. **Bounded reaction latency**, firm real-time loop, degrade towards
   locked. (NFR)

## 2. Inputs and outputs

| Signal | Source | Rate | Use |
|---|---|---|---|
| Rope tension `T` | Load cell + HX711 | 80 Hz | slack control, fall/hang detection |
| Rope position `x`, speed `v` | Motor encoder → wheel | ≥ 1 kHz edges, sampled in the loop | take-up/pay-out control, overspeed, slip check |
| Battery voltage | ADC GPIO 35 | ~10 Hz | battery state |
| Buttons | **wired on the device** (wireless remote = future work) | event | mode changes, lower, pull |
| Motor | TB6612FNG (no current sense) | — | take in / pay out rope |
| Pawl servo (DF9GMS) | GPIO 27 | — | **lift** = allow pay-out; released = locked (spring) |
| Cam servo (Parallax Standard Servo, positional) | GPIO 26 | — | open / close cam on the rope. Pulse = angle (commanded position; no feedback signal to the ESP32) |
| Feedback | LEDs / buzzer [OPEN] | — | mode, battery, warnings |

Rope length from the encoder is an **estimate** (the rope can slip on the
wheel); tension is the primary signal.

## 3. Key mechanical fact that shapes the logic

The ratchet lets the wheel turn **freely in the take-in direction** and
**blocks pay-out** while the pawl is down. So:

- Taking in rope never needs the pawl lifted → in climbing mode the pawl can
  stay **down all the time**, and a fall is held **mechanically**, without
  waiting for software.
- **Paying out** (lowering, giving slack) is the only moment the device is
  "open", and the only moment where software reaction time is critical.
- Lifting the pawl under load is impossible → always **un-load first**
  (motor takes in a few degrees), then lift.

[PROPOSED] Design principle: *the pawl is down except while paying out
under explicit control, and any doubt drops it.*

## 4. Proposed state machine [PROPOSED]

Mode selection: **TOP-ROPE** or **LEAD** chosen in IDLE before climbing.

```
            power on
               │
            BOOT ──► SELF_CHECK ──fail──► FAULT
                          │ ok
                          ▼
   ┌──────────────────► IDLE ◄──────────────────────┐
   │   (pawl down, motor off, waiting for remote)  │
   │                      │ remote "start climbing"│
   │                      │ (blocked if battery low)│
   │                      ▼                         │
   │                   CLIMB ──T fast rise / high──► HOLD
   │        (pawl down, motor takes in slack)        │ (fall or hang held)
   │                      ▲                          │
   │                      └──climber back on wall────┘
   │                           or remote "resume"
   │
   │   remote "lower" held (from IDLE, CLIMB or HOLD)
   │                      ▼
   │                   LOWER: unload → lift pawl → open cam → pay out at v_lower
   │                      │ button released / overspeed / fault
   │                      ▼
   └──────────────── drop pawl → HOLD/IDLE

   any state ──sensor lost / brown-out / watchdog──► FAULT
             (motor off, pawl servo off = locked, cam closed, buzzer)
```

### 4.1 BOOT / SELF_CHECK
- All actuator outputs low → pawl locked by its spring, motor off.
- Check battery voltage, HX711 responding and plausible, encoder present.
- **Tare** the load cell with the rope unloaded [OPEN: when/how].
- Move cam and pawl servos to known positions.
- If anything fails → FAULT.

### 4.2 IDLE
- Pawl down, motor off. Shows battery and mode.
- Accepts: start climbing, lower, pull rope (manual take-in).

### 4.3 CLIMB — slack management
- Keep a small target tension `T_ref` (rope just taut, not pulling the
  climber). Control law, e.g.:
  - `T < T_low` (slack appeared) → motor takes in, speed rising with
    `T_ref − T`, capped at `v_takein_max`.
  - `T_low ≤ T ≤ T_high` → motor stops.
  - `T > T_high` → climber loads the rope (rest, fall, or wants slack) →
    see HOLD / slack on demand.
- Pawl stays down; cam per §6 question.
- `T_ref`, `T_low`, `T_high`, `v_takein_max` **[OPEN — from bench measurements]**.

### 4.4 Fall vs. hang vs. "give me slack"
Signals available at the device: `T(t)`, `dT/dt`, and whether rope tries to
leave (encoder, if the rope slips or the pawl is up).

| Situation | Typical signature [to be measured] | Reaction |
|---|---|---|
| Fall | `T` jumps far above body-weight level in a short time | already held by pawl → close cam, motor off, → HOLD |
| Hang / rest | `T` rises to a steady "body weight" level | → HOLD |
| Clipping / quick move | short, small tension spikes | ignore (filter) |
| Climber needs slack | [OPEN — see §10 Q5] | controlled pay-out |

### 4.5 HOLD
- Pawl down, cam closed (backup against rope slip), motor off.
- Resume to CLIMB when the climber is back on the wall: `T` falls back to
  near `T_ref` and stays there for `t_resume` [OPEN], or remote "resume".

### 4.6 LOWER (rappel)
1. Only while the remote "lower" button is **held** (dead-man).
2. Motor takes in a few degrees to un-load the pawl.
3. Lift pawl; open cam.
4. Pay out at a controlled speed `v_lower` [OPEN], motor acting as the
   brake.
5. Button released, overspeed (`v > v_lower_max`), link lost or any fault →
   stop motor, **drop pawl**, close cam → HOLD (or IDLE if rope unloaded).

### 4.7 PULL ROPE (future remote button — not on the wired prototype, Q13)
- Take in rope at a fixed slow speed while held; limited by a maximum
  tension so the climber is not pulled off [OPEN].

### 4.8 Battery
- `V > V_low` normal; `V_low ≥ V > V_crit` warning; `V ≤ V_crit` critical.
- Start-up with low battery → CLIMB not allowed.
- Low during session → only LOWER allowed, buzzer pattern.
- Thresholds from the 12 V VRLA battery (cut-off ≈ 10.5 V) [OPEN].
- Implemented so far (2026-12-24): voltage and estimated % (resting-voltage
  table) measured and shown (`lib/Battery`); no thresholds or behaviour yet.

### 4.9 FAULT
- Motor off, pawl servo **unpowered** (spring locks), cam closed, buzzer.
- Exit only by power cycle or remote reset with rope unloaded [OPEN].

### 4.10 Lead climbing [DECIDED that it is in scope; logic PROPOSED]
In lead the climber pulls rope **out** of the device while climbing and
clipping, so the device must **pay out** with the pawl lifted most of the
time. Consequences:
- The fall is no longer held mechanically by default: the firmware must
  detect it and **drop the pawl + close the cam** within a bounded time.
- Pay-out control: keep `T` at a small value by feeding rope as the climber
  pulls (`T > T_feed` → pay out, faster with more tension).
- Fall signature in lead: rope speed out and `dT/dt` rise sharply; a clip
  pull is shorter and slower [to be measured].
- Fail-safe still holds: if the servo loses power the spring drops the pawl.
- Reaction-time budget = detection (≥ 1 HX711 sample, 12.5 ms, plus
  filtering) + pawl servo travel + cam servo travel. Must be measured early,
  because it also decides Q4 (cam open vs. lightly touching).

## 4.11 Implemented so far: main program v0.1 (2026-12-21)

A first, simplified version runs the modes IDLE / CLIMB / FEED / LOWER /
FALL / FAULT with a simulated load cell and keyboard commands. It differs
from the proposal above on purpose (owner's choices for a simple start):
in CLIMB the pawl is lifted and the motor pays out 5 turns when rope is
pulled; in LOWER the pawl stays engaged and only the cam moves, under PID
control of the tension; resume after a fall is a key → CLIMB. Details:
`docs/MAIN_PROGRAM.md`.

## 5. Software structure [PROPOSED → partly implemented 2026-12-21: `lib/Logic`, `lib/Pid`, `lib/TensionSim`, `src/app`, `src/console`]

- **Core 1 — control task** at a fixed period (e.g. 500 Hz for encoder
  speed and servos; tension updates at 80 Hz). Runs the state machine.
- **Core 0** — remote link, serial console, logging.
- Hardware **watchdog** on the control task; any reset boots into the
  locked state.
- All thresholds in `config.h`; detection logic in `lib/Logic/` with
  no Arduino dependency so it can be unit-tested on the PC with recorded
  tension traces.
- **Data logging** of `T`, `x`, `v`, state at the loop rate — needed to
  choose the thresholds and for the thesis test chapter.

## 5b. Wired user interface (prototype) [DECIDED, details PROPOSED]

| Control | Behaviour |
|---|---|
| **Mode/Start** button | In IDLE: short press cycles LEAD / TOP-ROPE, long press starts climbing. In HOLD: press = resume climbing. |
| **Lower** button (held) | LOWER sequence while held; released → pawl down → HOLD. |
| **Stop/lock** button | Any state → motor off, pawl down, cam closed → IDLE/HOLD. |
| LEDs | Mode, state (climbing / holding / lowering), battery level, fault. |
| Buzzer (if available) | Mode change, low battery, fault. |

## 6. Biggest risks / unknowns

1. Distinguishing fall vs. hang vs. "wants slack" with only tension.
2. Whether the gear motor can hold/brake a climber while lowering
   (back-driving the GM25-370 gearbox) — must be measured.
3. Rope slip on the wheel during a fall (cam must cover it).
4. 80 Hz tension rate → ≥ 12.5 ms per new sample; enough while the pawl is
   down, tight while paying out.

## 7. Bench-test plan to get the missing numbers

1. Servo end points (in progress), pawl lift angle, cam open/closed angles.
2. Encoder counts per output revolution → rope mm per count.
3. Load cell calibration with known weights.
4. Record `T(t)` for: dropping a test mass a short distance, hanging the
   mass steadily, pulling by hand → first thresholds.
5. Lowering a test mass with the motor: speed vs. duty, can it hold?

## 8. Not covered yet

Manual override lever detection, remote-control hardware, UI hardware,
logging medium, Wi-Fi/BLE use.

## 9. Proposed pins for the UI [PROPOSED — Q15]

Free pins on the board: 4, 13, 21, 22, 34, 36, 39 (GPIO 23 is the
TB6612FNG STBY since 2026-12-06).

| Function | GPIO | Note |
|---|---|---|
| Button Mode/Start | 34 | input-only, external 10 kΩ pull-up to 3.3 V |
| Button Lower | 36 (VP) | input-only, external 10 kΩ pull-up to 3.3 V |
| Button Stop/lock | 39 (VN) | input-only, external pull-up |
| LED green (OK / mode) | 4 | 220–330 Ω series |
| LED red (fault / battery) | 13 | 220–330 Ω series |
| Buzzer | 21 or 22 | only if no I²C display is added; via transistor if > 10 mA |
| Reserved | 21, 22 | I²C for a future display |

Pins are now tight: a buzzer **and** a display cannot both be added
without freeing a pin (e.g. one addressable RGB LED instead of two LEDs).

## 10. Questions and answers (decision log)

| # | Question | Answer | Date |
|---|---|---|---|
| Q1 | Climbing style: top-rope only, or lead as well? | **[DECIDED] Both top-rope and lead.** Lead needs pay-out while climbing (pawl lifted) → software reaction time becomes critical; see §4.10. | 2026-12-03 |
| Q2 | Where is the device: on the ground (spring + load cell to a ground anchor, as in the overview) or at the top anchor (thesis FR §2.3 says "mounted on the anchor point")? | **[DECIDED] On the ground**, anchored through spring + load cell. Thesis FR §2.3 wording to be corrected. | 2026-12-03 |
| Q3 | Remote control technology? | **[DECIDED] Wireless remote = future work** (would be a 2nd ESP32, likely ESP-NOW). Prototype uses **wired buttons on the device**. | 2026-12-03 |
| Q4 | Cam position during normal climbing? | **[DECIDED, to be validated] Open while climbing, closed by the servo on a fall.** If the measured reaction time is too long, fall back to "lightly touching" (Grigri-like) — but the owner wants to keep take-in efficiency (no extra friction). | 2026-12-03 |
| Q5 | How does the climber get slack when needed (clipping, down-climbing a move)? | [OPEN] | |
| Q6 | Automatic resume after a fall in the first prototype, or remote button only? | **[DECIDED] v1: resume with the Mode/Start button only.** Automatic resume (thesis FR §2.2) added later, once real tension recordings exist. | 2026-12-03 |
| Q7 | Who holds the remote: the climber, a person on the ground, or both? | Deferred: wireless remote is future work (Q3). | 2026-12-03 |
| Q8 | User feedback hardware: LEDs, buzzer, display? | **[DECIDED] LEDs now.** Buzzer if one is available in the lab (thesis FR §2.4 requires a sound warning on low battery). Small display maybe later. | 2026-12-03 |
| Q9 | Exit from FAULT: power cycle only, or remote reset? | [OPEN] | |
| Q10 | Data logging medium for tests: serial to PC, SD card, Wi-Fi? | [OPEN] | |
| Q11 | Start procedure: what must the user do before climbing (tare, test lock, select rope diameter)? | [OPEN] | |
| Q12 | Development order between top-rope and lead? | **[DECIDED] Lead first** (the most demanding case: software fall detection with the pawl lifted). Top-rope after. | 2026-12-03 |
| Q13 | Which wired buttons on the device? | **[DECIDED] Mode/Start** (select mode, start, resume after a fall), **Lower** (held, dead-man), **Stop/lock**. No "pull rope" button for now (thesis FR §2.3 mentions one on the remote). | 2026-12-03 |
| Q14 | Should Stop/lock also cut the servo supply in hardware (spring drops the pawl even if the firmware hangs)? | [OPEN] | |
| Q15 | Pins for buttons and LEDs (proposal in §9)? | [OPEN] | |
| Q16 | Lead: target rope tension while paying out, and how fast must rope be fed when clipping? | [OPEN — measure] | |
| Q17 | The cam servo turned out to be a **continuous-rotation** Parallax (no position). How does the firmware know the cam is open / closed? Options: Feedback 360° model (if it has a yellow 4th wire), end-stop switches or hall sensor on the cam, timed run against mechanical stops, or a positional servo instead. Also affects Q4 (reaction time). | **[DECIDED] Positional servo**: the owner replaced it with a Parallax Standard (positional) servo. The firmware commands the cam angle; it still gets no feedback that the cam really reached it (an end switch on the cam stays an option). | 2026-12-20 |
