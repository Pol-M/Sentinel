# Sentinel – Project Overview (for firmware development)

*Last updated: 2026-12-27 (rev. 16 — thesis restructured: 1 Introduction, 2 Background and State of the Art (standards moved here), 3 Requirements, 4 System Design (final design), 5 Development Process (iterations, tools), 6 Implementation (incl. former Deployment), 7 Testing and Results, 8 Discussion, 9 Conclusion; bibliography fixed). Written from the design conversations with the project owner (a master's student; thesis documents are in English, day-to-day discussion in Catalan). Read this entire file before writing any firmware. This file is the **authoritative project summary**: it is updated every time the project changes, and it wins over any other document.*

> **How to read this document.** Every statement is tagged where it matters:
> **[DECIDED]** = the owner chose it. **[ASSUMED]** = a working assumption, not measured. **[OPEN]** = not decided yet — ask the owner, do not guess.
> This is a **safety-relevant mechanism** (it holds a climber's rope in a fall). Never invent thresholds, timings or behaviours on your own: propose, explain, and confirm with the owner.

---

## 1. What Sentinel is

**Sentinel** is the owner's master's thesis (TFM): an **electric, automatic, assisted-braking belay device** — informally "an electric Grigri". It is meant to **replace the second person (the belayer)** in rope climbing.

A conventional belay device (e.g. the Petzl Grigri) is operated by a human who pays out and takes in rope while the climber moves, and who holds the rope when the climber falls. Sentinel does this with a motor and sensors:

- A **motor-driven grooved wheel** (V-groove; the motor has a hall encoder) grips the rope and **gives or takes in rope** as the climber moves.
- A **cam**, pinched onto the rope by a **servo**, **clamps the rope in a fall**.
- A **pawl-and-ratchet** mechanism **locks the wheel** mechanically so the rope cannot run out.
- The whole device is **anchored to the ground through a spring** (shock absorption) with a **load cell** between the anchor and the device that measures rope tension.

The current work is the **first prototype** (3D-printed in PLA, with some metal parts). It is a research prototype, **not** a certified product and **not to be loaded with a person**. Tests are to be done with controlled weights.

---

## 2. Mechanical concept (how the pieces work together)

```
 climber ── rope ──►  [ idler / pinch roller ]
                         │  (spring pushes rope into the groove)
                     ┌───▼────────────┐
                     │  DRIVE WHEEL   │◄── gear ◄── DC MOTOR (via TB6612FNG)
                     │  V-groove 45°  │
                     │  + RATCHET     │◄── PAWL (spring-engaged, servo lifts it)
                     └───┬────────────┘
                         │ rope exits
                     [  CAM  ] ◄── servo + linkage (pinches rope)
                         │
                       rope free end
 Device ── load cell ── spring ── ground anchor
```

### 2.1 Drive wheel (capstan friction)
- Single wheel with a **V-groove, α = 45°**, rope wraps ≈ **160°** (θ ≈ 2.79 rad). **[DECIDED]**
- Rope diameter range **7–11 mm**. **[DECIDED]**
- Capstan relation: `T_free = W / e^(μ'·θ)` with `μ' = μ / sin(α/2)`. With **μ = 0.3 [ASSUMED, to be measured]**, `μ' ≈ 0.78`, so the wheel reduces the tension by a factor of ≈ **8.9** between the loaded and free side.
- The rope runs **under** the wheel (C-shaped path); loaded rope goes up on one side, the free end leaves up on the other.
- The wheel and the cam share the same shaft layout. A **D-flat** on the shaft plus grub screws/inserts transmits drive torque from the gear; the **pawl locks the wheel directly** so fall loads do not pass through the shaft/grub screw (**[DECIDED]** design intent).

### 2.2 Pinch idler (spring-loaded roller)
- A free-rotating roller sits **below** the drive wheel and is pushed up by a spring so the rope always touches the drive wheel, even when slack. **[DECIDED]**
- Mounted on a **pivoting fork arm** (40 mm), spring from a **compression spring on an M2 rod**, adjustable preload via a nut. Spring force is small (a few N, **to be tuned**). A mechanical stop keeps the geometry under high rope tension.
- Electronics do not touch this subsystem (no sensor on it).

### 2.3 Cam (the rope clamp)
- The cam pinches the rope against a fixed surface. Its working face is a **logarithmic spiral**, `r(φ) = r0·e^(φ·tanβ)`, with **β = 13°** constant, so the self-locking condition `tanβ ≤ μ` holds for **every rope diameter** (7–11 mm, including the rope being flattened up to ~50%). **[DECIDED]**
- The cam rotates **≈ 67°** to cover that whole range of rope thickness (earlier calculations assumed 20°, which was wrong). **[ASSUMED]** values: r0 = 25 mm, flattening 50%.
- Closing torque: `M = N·R·(μ·cosβ − sinβ)`; the rope's own friction tends to tighten the cam (self-energising). The servo's role is to **position/hold/release** the cam; a **mechanical stop** takes the fall force so the servo gears are not back-driven by shock.
- Linkage: servo horn → steel wire Ø1.2 mm (or M2 rod with ball link) → cam arm. The linkage works mainly in **tension**.

### 2.4 Pawl and ratchet (the wheel lock)
- A **ratchet wheel** (sawtooth: radial locking face + ramp; teeth around the full 360°; roughly **16–24 teeth [OPEN]**) on the drive shaft and a **pawl** pivoting on the tangent through the contact point. **[DECIDED]**
- The pawl is **spring-loaded into the engaged position**: with no power it is locked. **Fail-safe default = locked.** **[DECIDED]**
- The **DF9GMS micro servo only lifts the pawl** (through a light rod); it never carries load. The cam has its own, separate Parallax Standard servo.
- **Direction logic:** the ramp lets the wheel turn freely in the **take-up** direction (rope in); the radial face blocks the **pay-out** direction. To pay out rope (lowering) the pawl must be lifted.
- **Critical constraint:** the pawl **cannot be lifted while the wheel is loaded** (friction on the radial face is far too high for the servo). The release sequence must first **un-load the pawl** (motor takes up a few degrees of rope), then lift the pawl. **[DECIDED]**

### 2.5 Ground anchor and load cell
- The device is tied to the ground by a **spring**; a **S-type load cell (≈ 200 kg range [OPEN – depends on peak fall force, not yet computed])** sits between the anchor and the device and measures the **rope/anchor tension**. **[DECIDED]**
- Read through an **HX711** at **3.3 V**, **80 SPS** mode.

---

## 3. Hardware list

| Item | Spec | Notes |
|---|---|---|
| Microcontroller | **ESP32-WROOM-32D DevKit, 38 pins, USB-C [DECIDED]** (photo `firmware/figures/20261203_211207.jpg`) | Pin assignment in §3.1 and `docs/hardware/pinout.md`. |
| Drive motor | **GM25-370 DC gear motor, 400 rpm** (assume 12 V version **[ASSUMED]**), Ø4 mm D-shaft, **with 2-channel hall encoder [DECIDED]** | Driven through a gear pair to the wheel shaft (ratio **[OPEN]**). Encoder on the motor shaft (before the gearbox). Counts per **output** revolution = **923** (x4 decoding; measured by hand 920 / 925, 2026-12-21). Counts per **motor** revolution (4 × encoder PPR) **[OPEN]** → gearbox ratio = 923 / that (≈ 1:21 if the encoder is 11 PPR — not confirmed). Encoder powered at **3.3 V**. |
| Motor driver | **SparkFun TB6612FNG** dual H-bridge breakout, channel A used **[DECIDED, 2026-12-06 — replaces the L298N; SparkFun board confirmed 2026-12-20]** | MOSFET bridge, low voltage drop. VM 2.5–13.5 V (15 V abs. max) — a 12 V battery is fine, a battery **on charge (≈14.4 V) is not**. **1.2 A continuous / 3.2 A peak per channel**: may be tight for the GM25-370 stall current **[verify motor stall current]**; channels A+B can be paralleled for 2.4 A. Logic VCC 3.3 V. `PWMA` = speed (20 kHz), `AIN1/AIN2` = direction, `STBY` low = standby. **No current sensing.** Has thermal shutdown. Filter capacitors on board; output pins printed A01/A02. How it works and how to test it: `docs/bench/motor_tester.md`. |
| Servo – cam | **Parallax Standard Servo (positional)** — drives the cam **[DECIDED, 2026-12-20 — replaces the continuous-rotation Parallax]**. Model assumed #900-00005 **[ASSUMED, confirm]**. | **Positional:** pulse = angle; datasheet ≈ 0.75–2.25 ms for ≈ 0–180° (`config.h` → `SERVO_CAM_CAL` = {750, 2250, 1000, 2000} **[ASSUMED, verify on bench]**). The firmware commands the angle but receives no feedback that the cam reached it. Torque ≈ 0.27 N·m is a recollection from the datasheet **[verify]**. **The torque for the cam is not yet confirmed sufficient** for a 100 kg design load. Needs a mechanical stop so fall shock does not reach the servo gears. |
| Servo – pawl | **DFRobot DF9GMS** 9 g micro servo **[DECIDED, 2026-12-03 — replaces the SG90]** — lifts the pawl. | Only lifts the pawl against a light spring, never carries load. Torque, pulse range and gear material not yet checked against the datasheet **[verify]**; treat as a small servo: avoid shock and end-stop stalling. Must be the 180° positional version: owner confirmed on 2026-12-20 that the pawl servo is positional (model assumed still the DF9GMS **[confirm]**). |
| Load cell | S-type, ~200 kg, **[to be bought]** | With HX711, 3.3 V. |
| Battery | **Biltema 80-424, 12 V / 1.2 Ah VRLA** (rests at 12.8 V) | Cut-off ≈ **10.5 V**. A load test is still needed (`bench_system` shows the sag). Protection proposal **[ASSUMED]** (`bench_wiring.md` §7): F1 3 A main fuse at battery + and a switch; F2 2 A motor branch; F3 2 A buck input; capacitors 1000 µF at the servos, 100 µF at TB6612 VM, 470 µF at the buck input. Relay as a second motor cut-off: **[OPEN]**, not needed on the bench (STBY pull-down keeps the motor off during reset). |
| Regulator | **DFRobot DFR0379** buck (LM2596), 4–40 V in, 1.25–37 V adjustable out, 3 A / 20 W, with display **[DECIDED, 2026-12-04]** — **one buck feeds both the ESP32 and the servos** at 5.0 V | Set to 5.0 V before connecting anything. Servo peaks can brown-out the ESP32 on a shared rail: bulk capacitor ≈ 1000 µF at the servos. |
| Battery monitor | Voltage divider **47 kΩ + 10 kΩ** into **GPIO 35** (ADC1, input-only), 100 nF to GND | **Implemented 2026-12-24** (`lib/Battery`, read by `src/app/Hardware` at 10 Hz, 16-sample average, `analogReadMilliVolts`). V_bat = V_pin × 5.7 × `BATT_CAL_GAIN` (to calibrate with a multimeter in `bench_system`). Percentage from the typical resting-voltage table (11.8 V = 0 %, 12.7 V = 100 %), display only; reads low under load. Build: `docs/hardware/bench_wiring.md` §6. |

### 3.1 Pin assignment (ESP32-WROOM-32D) [DECIDED, 2026-12-03]

Source of truth in code: `firmware/include/pins.h`; wiring notes in `docs/hardware/pinout.md`.

| Function | GPIO |
|---|---|
| Cam servo (Parallax) signal | 26 |
| Pawl servo (DF9GMS) signal | 27 |
| TB6612FNG PWMA / AIN1 / AIN2 / STBY | 25 / 33 / 32 / 23 |
| Motor encoder A / B | 18 / 19 |
| HX711 DOUT / SCK (planned) | 16 / 17 |
| Battery divider ADC | 35 (ADC1) |
| Free | 4, 13, 21, 22, 34, 36, 39 |

Avoided: 6–11 (flash), 0/2/5/12/15 (strapping), 1/3 (USB serial), 14 (PWM burst at boot).

**Sensors/IO not yet defined [OPEN]:** end stops or position feedback for the cam and the pawl, a rope-motion sensor independent of the motor encoder, a user interface (buttons, LED, buzzer), any emergency/lower command, logging/communications (serial, BLE, Wi-Fi).

---

## 4. What the firmware needs to do (high level)

> **Detailed behaviour, state machine and the full question/answer log live in `docs/FIRMWARE_LOGIC.md`.** Decisions so far (2026-12-03):
> - **Both lead and top-rope** are in scope; **lead is developed first**. In lead the pawl is lifted while paying out, so fall detection + pawl drop time is critical.
> - Device sits **on the ground**, anchored through spring + load cell.
> - Wireless remote = **future work**. Prototype has **wired buttons**: Mode/Start, Lower (held, dead-man), Stop/lock.
> - Feedback: **LEDs** (buzzer if available; display maybe later).
> - **Cam open while climbing, closed on a fall** — to be validated by reaction-time tests; fallback is "lightly touching".
> - After a fall: **resume with the button** in v1; automatic resume later.


Nothing below is fully specified. It is the **intended scope** — turn it into a concrete design only after confirming each point with the owner.

1. **Read tension** from the load cell (HX711) continuously, with filtering, tare and a calibration factor stored in non-volatile memory.
2. **Feed / take up rope** by driving the motor through the TB6612FNG (PWM + direction + standby): give rope when the climber moves up (low tension, slack to avoid pulling the climber), take it in when slack builds.
3. **Detect a fall** (a rapid rise in tension) and **react**: engage/close the cam via the servo and let the pawl lock the wheel. **Detection thresholds, rate-of-change limits and timing are [OPEN] and must be defined from measurements.**
4. **Control the cam servo (Parallax Standard, positional)** (with the mechanical stop taking the load) and the **pawl servo (DF9GMS)** (lift only). They are two independent servos with separate PWM outputs and separate endpoint calibration.
5. **Lowering sequence:** un-load the pawl (motor takes up slightly) → lift pawl → pay out rope under control → re-engage pawl.
6. **Monitor the battery** and enter a safe state when voltage is low.
7. **Fault handling:** sensor failure, brown-out, communication loss, over-tension, motor stall (no current sensor: infer from encoder vs. commanded duty **[OPEN]**).

### Suggested architecture (a proposal, not a decision)
- A simple **finite state machine**, for example: `BOOT → SELF_CHECK → IDLE/HOLD → FEED → TAKE_UP → FALL_ARREST → LOWER → FAULT`.
- Run the **control loop on one core with a fixed period** (e.g. 100–500 Hz depending on the HX711 rate) and keep communication/logging on the other core (if dual-core).
- Hardware **watchdog** and a defined **safe state** after any reset.
- Hardware parameters in a single `config.h` (pins, gains, thresholds, limits) so nothing is magic-numbered.
- Everything testable **on the bench without rope** first (simulated tension, servos unloaded).

---

## 5. Safety principles for whoever writes the firmware

1. **Default to the locked state.** The pawl is spring-engaged so loss of power keeps it locked. Firmware must never rely on being alive to keep the device safe.
2. **The servo must never be the load path.** Fall forces go through the pawl and the cam stop, not through the servo or its linkage.
3. **Never lift the pawl under load.** Always un-load first.
4. **Do not invent thresholds.** Fall detection, maximum tension, timing and motor limits must come from measurements and the owner's decisions.
5. **No claim of safety.** This is an experimental prototype. Do not describe the firmware or the device as "safe", "certified" or suitable for human loads.
6. **Prototype material caveat:** parts are 3D-printed PLA (brittle, creeps, softens at ~55–60 °C). Tests must use controlled weights with protection, not a person.

---

## 6. Current status and what is still unknown

**Done / decided:** overall concept; board (ESP32-WROOM-32D) and pin assignment; Parallax Standard (positional) = cam, DF9GMS = pawl; motor with hall encoder; firmware toolchain and folder structure (§8); wheel geometry (α = 45°, θ ≈ 160°); cam with β = 13° log-spiral face; pawl-and-ratchet principle with fail-safe spring; pinch idler with compression spring; load cell between ground spring and device; battery and regulator plan; most 3D-printing and assembly details; the log-spiral cam face already modelled in SolidWorks.

**Open items that affect the firmware:**
- **Cam position** — closed 2026-12-20: the cam servo is now positional (commanded angle). Whether an end switch on the cam is also needed to confirm closure is still open.
- Encoder **counts per motor revolution** (encoder PPR; label or bench `m` / `e`) → real gearbox ratio. Counts per output revolution done (923).
- The servo travel mapping (cam ≈ 67° of rotation → servo rotation through the horn/linkage geometry, depends on the item above; pawl lift angle). Cam and pawl servo end points to measure (`bench_servos`).
- **Power budget:** ESP32 + both servos share the DFR0379 (3 A max); check combined servo stall current, avoid driving both against end stops at once, and watch for ESP32 brown-out resets.
- **Cam default state** when unpowered (open or closed) and how it is restored.
- **Fall detection** criteria and reaction time budget.
- **Gear ratio** and the real motor speed/torque at the wheel; rope speed limits.
- **Spring-to-ground** stiffness and expected **peak fall force** (determines load-cell range and thresholds).
- **Measured μ** of the rope on the wheel and cam.
- Logging medium for tests; pins for buttons/LEDs (proposal in `docs/FIRMWARE_LOGIC.md` §9).
- GM25-370 stall current vs. TB6612FNG limits (1.2 A cont. / 3.2 A peak per channel); parallel channels if needed.
- Battery state of charge / load test (guide in `docs/hardware/bench_wiring.md`).

## 7. Practical notes for Claude Code
- Ask the owner before assuming anything tagged **[OPEN]** or **[ASSUMED]**.
- Toolchain **[DECIDED]**: PlatformIO + Arduino framework, `espressif32@6.9.0` (Arduino-ESP32 core 2.x, LEDC API `ledcSetup/ledcAttachPin`).
- Servos and motor use LEDC directly through our own small modules (no ESP32Servo dependency). HX711 library still to choose.
- Provide **calibration routines** (load-cell tare/scale, servo end points, battery divider) and a **serial debug console** so everything can be tuned on the bench.
- Keep the **mechanical constants** documented in code comments: wheel radius, gear ratio, cam angle range, servo horn radius — currently several are **[OPEN]**.

---

## 8. Firmware structure and status [DECIDED, 2026-12-03]

Repository layout: `firmware/` (PlatformIO), `thesis/` (LaTeX thesis + proposal; thesis chapters: Introduction, Background and State of the Art, Requirements, System Design, Development Process, Implementation, Testing and Results, Discussion, Conclusion), `docs/` (dev log, pinout, engineering notes), `CAD/` (local only). Agent rules: `CLAUDE.md` and `.cursorrules` (same content).

The PlatformIO project lives in **`firmware/`** (open `firmware/` or `Sentinel.code-workspace` in VS Code).

```
firmware/
├── figures/         # hardware photos (board pinout)
├── platformio.ini   # envs: sentinel (main) + bench_servos, bench_servo_cam, bench_servo_pawl, bench_motor, bench_system
├── include/         # pins.h (GPIO map), config.h (constants, calibration, limits)
├── src/
│   ├── main.cpp     # main program v0.1: 50 Hz loop  inputs -> Controller -> Hardware -> Console
│   ├── app/         # Hardware: servos, motor, encoder (only place that touches pins)
│   ├── console/     # Console: single keys, status panel, CSV graph mode
│   └── bench/       # bench test programs, one PlatformIO env each
├── lib/             # drivers: ServoPwm, Motor (TB6612FNG), MotorEncoder, AnsiScreen
│                    # pure C++ (host-testable): Logic (Controller state machine), Pid, TensionSim
│                    # Battery (divider -> volts, %)
│                    # to come: LoadCell, Buttons, Storage
└── test/            # (to come) unit tests, `pio test -e native`
```

Rule: **`lib/Logic` decides, `src/app` acts, `src/console` talks.**

**Main program v0.1 [DECIDED by the owner 2026-12-21, simple first version; guide `docs/MAIN_PROGRAM.md`]:** keyboard stands in for the buttons, load cell simulated (`lib/TensionSim`: keys + noise/drift; in LOWER the tension drops as the cam opens).
- **IDLE** (start-up, STOP): pawl engaged, cam closed, motor off.
- **CLIMB** (`u`): pawl lifted, cam open, motor free; a small positive encoder movement (rope pulled out, 46 counts **[ASSUMED]**) → **FEED**: motor pays out **5 output turns** (30 % duty **[ASSUMED]**), back to CLIMB. Feed stall (500 ms), wrong direction or timeout (8 s) → **FAULT** (only STOP clears it).
- **LOWER** (`l`): pawl engaged, cam closed, motor off (**owner's choice for v0.1**, although the ratchet then blocks pay-out — the agreed lowering sequence of `docs/FIRMWARE_LOGIC.md` §4.6 comes later); after 300 ms the **cam is PID-controlled on the tension** (high tension → opens, low → closes; max opening 0.25 of travel **[ASSUMED]**; gains and setpoint changeable at run time).
- **FALL** (`f`, simulated): pawl engaged, cam closed, motor off. **RESUME** (`r`) → CLIMB (owner's decision).
- Servo positions `PAWL_US_*` / `CAM_US_*` in `config.h` are **placeholders** until measured on the mechanism. `MOTOR_INVERTED` sets + duty = pay out.

**Status:** all six environments compile. `bench_system` (2026-12-24, guide `docs/bench/system_tester.md`) runs both servos and the motor at the same time (servo cycling + motor = STRESS run) and shows the battery voltage, its sag, the last reset reason and a brown-out counter; not yet run on hardware. The main program panel shows the battery voltage and estimated %. The main program v0.1 compiles and its logic was checked in a PC simulation (feed of 5 turns, fall/resume rules, PID 700 N → 300 N in ≈ 4 s, stall fault); **not yet run on the board**. `bench_servos` has been run on hardware with both positional servos (works; 2026-12-20). `bench_motor` has been run on hardware too (works; counts per output rev measured 2026-12-21). Servo end points are found with `bench_servos` (both servos, single-key control, guide in `docs/bench/servo_tester.md`); `bench_servo_cam` / `bench_servo_pawl` are the older line-command versions. The motor is tested with `bench_motor` (single-key, guide `docs/bench/motor_tester.md`): signed duty with the arrows, run/stop, 2 s timed run, coast/brake, encoder count, counts/s, peak; counts per output turn (`N k`) and per motor turn (`N m` by turning the encoder disc, or `PPR e`) set on the bench; output and motor rpm (now, 1 s average, peak, run average), turns, and the gear ratio. Both testers only re-send changed screen lines (`lib/AnsiScreen`). `bench_servos` treats both servos as positional: mark MIN/MAX ends, travel in µs and nominal degrees, slow sweep (`g`) and full-speed jump between the marks (`j`). Next steps: run the servo and motor bench tests, record the cam and pawl end points (`SERVO_CAM_CAL`, `SERVO_PAWL_CAL`) the encoder counts per motor revolution (`ENC_COUNTS_PER_MOTOR_REV`, gives the gear ratio) and the motor speed vs duty curve.

**Bench-only limits** (not device thresholds): motor duty capped at 60 %, each run auto-stops after ≤ 10 s, and `bench_motor` stops a run when the encoder sees no motion for 500 ms at ≥ 20 % duty **[ASSUMED, to confirm]**; servo pulses start narrow (1000–2000 µs) and can be widened from the console within 500–2600 µs (`bench_servos` moves freely within 500–2600 µs — `SERVO_US_ABS_MAX` widened from 2500 by the owner on 2026-12-21 to reach the MAX end — and only displays the `config.h` limits).
