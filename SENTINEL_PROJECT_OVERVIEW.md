# Sentinel – Project Overview (for firmware development)

*Last updated: 2026-12-03 (rev. 3 — pawl servo changed from SG90 to DFRobot DF9GMS). Written from the design conversations with the project owner (a master's student; thesis documents are in English, day-to-day discussion in Catalan). Read this entire file before writing any firmware. This file is the **authoritative project summary**: it is updated every time the project changes, and it wins over any other document.*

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
                     │  DRIVE WHEEL   │◄── gear ◄── DC MOTOR (via L298N)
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
- The **DF9GMS micro servo only lifts the pawl** (through a light rod); it never carries load. The cam has its own, separate Parallax servo.
- **Direction logic:** the ramp lets the wheel turn freely in the **take-up** direction (rope in); the radial face blocks the **pay-out** direction. To pay out rope (lowering) the pawl must be lifted.
- **Critical constraint:** the pawl **cannot be lifted while the wheel is loaded** (friction on the radial face is far too high for the servo). The release sequence must first **un-load the pawl** (motor takes up a few degrees of rope), then lift the pawl. **[DECIDED]**

### 2.5 Ground anchor and load cell
- The device is tied to the ground by a **spring**; a **S-type load cell (≈ 200 kg range [OPEN – depends on peak fall force, not yet computed])** sits between the anchor and the device and measures the **rope/anchor tension**. **[DECIDED]**
- Read through an **HX711** at **3.3 V**, **80 SPS** mode.

---

## 3. Hardware list

| Item | Spec | Notes |
|---|---|---|
| Microcontroller | **ESP32-WROOM-32D DevKit, 38 pins, USB-C [DECIDED]** (photo `figures/20261203_211207.jpg`) | Pin assignment in §3.1 and `docs/hardware/pinout.md`. |
| Drive motor | **GM25-370 DC gear motor, 400 rpm** (assume 12 V version **[ASSUMED]**), Ø4 mm D-shaft, **with 2-channel hall encoder [DECIDED]** | Driven through a gear pair to the wheel shaft (ratio **[OPEN]**). Encoder counts per output revolution **[OPEN]** — to be measured with the `bench_motor` test. Encoder powered at **3.3 V**. |
| Motor driver | **L298N** (already owned) | Motor only. Drops ≈ 2–3 V. **No current sensing.** Remove the 5V-EN jumper; supply logic 5 V from a buck. `ENA` = PWM speed, `IN1/IN2` = direction, `ENA` low = coast. |
| Servo – cam | **Parallax Standard Servo #900-00005 [DECIDED]** — drives the cam. | Torque ≈ 0.27 N·m is a recollection from the datasheet **[verify]**. **The torque for the cam is not yet confirmed sufficient** for a 100 kg design load. Needs a mechanical stop so fall shock does not reach the servo gears. |
| Servo – pawl | **DFRobot DF9GMS** 9 g micro servo **[DECIDED, 2026-12-03 — replaces the SG90]** — lifts the pawl. | Only lifts the pawl against a light spring, never carries load. Torque, pulse range and gear material not yet checked against the datasheet **[verify]**; treat as a small servo: avoid shock and end-stop stalling. Must be the 180° positional version, not the 360° continuous-rotation one. |
| Load cell | S-type, ~200 kg, **[to be bought]** | With HX711, 3.3 V. |
| Battery | **Biltema 80-424, 12 V / 1.2 Ah VRLA** (rests at 12.8 V) | Cut-off ≈ **10.5 V**. Fuse **3–5 A**. A load test is still needed. |
| Regulators | **Buck converters (D24V22F5, 5 V)**: one for servo(s), one for ESP32/logic | The servo must have its own 5 V supply. |
| Battery monitor | Voltage divider **47 kΩ + 10 kΩ** into an ADC pin | Use an **ADC1** pin (on classic ESP32 the plan was GPIO 35, input-only). Avoid ADC2 when Wi-Fi is active. |

### 3.1 Pin assignment (ESP32-WROOM-32D) [DECIDED, 2026-12-03]

Source of truth in code: `firmware/include/pins.h`; wiring notes in `docs/hardware/pinout.md`.

| Function | GPIO |
|---|---|
| Cam servo (Parallax) signal | 26 |
| Pawl servo (DF9GMS) signal | 27 |
| L298N ENA (PWM) / IN1 / IN2 | 25 / 33 / 32 |
| Motor encoder A / B | 18 / 19 |
| HX711 DOUT / SCK (planned) | 16 / 17 |
| Battery divider ADC (planned) | 35 (ADC1) |
| Free | 4, 13, 21, 22, 23, 34, 36, 39 |

Avoided: 6–11 (flash), 0/2/5/12/15 (strapping), 1/3 (USB serial), 14 (PWM burst at boot).

**Sensors/IO not yet defined [OPEN]:** end stops or position feedback for the cam and the pawl, a rope-motion sensor independent of the motor encoder, a user interface (buttons, LED, buzzer), any emergency/lower command, logging/communications (serial, BLE, Wi-Fi).

---

## 4. What the firmware needs to do (high level)

Nothing below is fully specified. It is the **intended scope** — turn it into a concrete design only after confirming each point with the owner.

1. **Read tension** from the load cell (HX711) continuously, with filtering, tare and a calibration factor stored in non-volatile memory.
2. **Feed / take up rope** by driving the motor through the L298N (PWM + direction): give rope when the climber moves up (low tension, slack to avoid pulling the climber), take it in when slack builds.
3. **Detect a fall** (a rapid rise in tension) and **react**: engage/close the cam via the servo and let the pawl lock the wheel. **Detection thresholds, rate-of-change limits and timing are [OPEN] and must be defined from measurements.**
4. **Control the cam servo (Parallax)** (positioning, with the mechanical stop taking the load) and the **pawl servo (DF9GMS)** (lift only). They are two independent servos with separate PWM outputs and separate endpoint calibration.
5. **Lowering sequence:** un-load the pawl (motor takes up slightly) → lift pawl → pay out rope under control → re-engage pawl.
6. **Monitor the battery** and enter a safe state when voltage is low.
7. **Fault handling:** sensor failure, brown-out, communication loss, over-tension, motor stall (no current sensor: infer from other signals **[OPEN]**).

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

**Done / decided:** overall concept; board (ESP32-WROOM-32D) and pin assignment; Parallax = cam, DF9GMS = pawl; motor with hall encoder; firmware toolchain and folder structure (§8); wheel geometry (α = 45°, θ ≈ 160°); cam with β = 13° log-spiral face; pawl-and-ratchet principle with fail-safe spring; pinch idler with compression spring; load cell between ground spring and device; battery and regulator plan; most 3D-printing and assembly details; the log-spiral cam face already modelled in SolidWorks.

**Open items that affect the firmware:**
- Encoder **counts per output revolution** (measure on the bench).
- The servo travel mapping (cam ≈ 67° of rotation → servo angle through the horn/linkage geometry; pawl lift angle).
- **Servo power budget:** both servos on the same 5 V buck; check the buck's current rating against their combined stall/peak current, and avoid driving both against end stops at once.
- **Cam default state** when unpowered (open or closed) and how it is restored.
- **Fall detection** criteria and reaction time budget.
- **Gear ratio** and the real motor speed/torque at the wheel; rope speed limits.
- **Spring-to-ground** stiffness and expected **peak fall force** (determines load-cell range and thresholds).
- **Measured μ** of the rope on the wheel and cam.
- User interface, logging and communication needs.
- Whether current sensing will be added.

## 7. Practical notes for Claude Code
- Ask the owner before assuming anything tagged **[OPEN]** or **[ASSUMED]**.
- Toolchain **[DECIDED]**: PlatformIO + Arduino framework, `espressif32@6.9.0` (Arduino-ESP32 core 2.x, LEDC API `ledcSetup/ledcAttachPin`).
- Servos and motor use LEDC directly through our own small modules (no ESP32Servo dependency). HX711 library still to choose.
- Provide **calibration routines** (load-cell tare/scale, servo end points, battery divider) and a **serial debug console** so everything can be tuned on the bench.
- Keep the **mechanical constants** documented in code comments: wheel radius, gear ratio, cam angle range, servo horn radius — currently several are **[OPEN]**.

---

## 8. Firmware structure and status [DECIDED, 2026-12-03]

The PlatformIO project lives in **`firmware/`** (open `firmware/` or `Sentinel.code-workspace` in VS Code).

```
firmware/
├── platformio.ini   # envs: sentinel (main) + bench_servo_cam, bench_servo_pawl, bench_motor
├── include/         # pins.h (GPIO map), config.h (constants, calibration, limits)
├── src/
│   ├── main.cpp     # main firmware — skeleton only (all actuator outputs held low)
│   ├── app/         # (to come) state machine, control task, safety
│   ├── console/     # (to come) serial debug/calibration console
│   └── bench/       # bench test programs, one PlatformIO env each
├── lib/             # ServoPwm, Motor (L298N), MotorEncoder (x4 quadrature, interrupts);
│                    # to come: LoadCell, Battery, Storage, Logic (host-testable)
└── test/            # (to come) unit tests, `pio test -e native`
```

**Status:** all four environments compile. Nothing has been run on hardware yet. Next steps: run the three bench tests, record the servo end points (`config.h` → `SERVO_CAM_CAL`, `SERVO_PAWL_CAL`) and the encoder counts per output revolution (`ENC_COUNTS_PER_OUTPUT_REV`).

**Bench-only limits** (not device thresholds): motor duty capped at 60 %, each run auto-stops after ≤ 10 s; servo pulses start narrow (1000–2000 µs) and can be widened from the console within 500–2500 µs.
