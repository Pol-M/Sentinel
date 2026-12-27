# Sentinel firmware

PlatformIO project for the ESP32-WROOM-32D DevKit (Arduino framework,
`espressif32@6.9.0` → Arduino-ESP32 core 2.x).

Open this folder (`firmware/`) in VS Code, or open `../Sentinel.code-workspace`,
so the PlatformIO extension finds `platformio.ini`.

## Layout

```
firmware/
├── platformio.ini        # envs: sentinel (main) + bench_* (one per bench test)
├── include/
│   ├── pins.h            # GPIO assignment (mirror: docs/hardware/pinout.md)
│   └── config.h          # constants, calibration, limits ([OPEN]/[ASSUMED] tags)
├── src/
│   ├── main.cpp          # main program: 50 Hz control loop wiring the parts below
│   ├── app/Hardware.*    # servos + motor + encoder + battery ADC; fractions -> pulses/duty
│   ├── console/Console.* # serial keys, status panel, CSV graph mode
│   └── bench/            # bench test programs, excluded from the main build
├── lib/
│   │   # hardware drivers (Arduino)
│   ├── ServoPwm/         # 50 Hz servo on LEDC
│   ├── Motor/            # TB6612FNG channel: PWM + direction + standby, coast, brake
│   ├── MotorEncoder/     # hall quadrature encoder, x4, interrupts
│   ├── AnsiScreen/       # terminal panel: only changed lines are re-sent
│   │   # pure logic (plain C++, no Arduino: unit-testable on the PC)
│   ├── Logic/            # Controller: state machine IDLE/CLIMB/FEED/LOWER/FALL/FAULT
│   ├── Pid/              # PID with anti-windup, derivative filter
│   ├── TensionSim/       # simulated load cell (until the HX711 is fitted)
│   ├── Battery/          # divider voltage -> battery volts + estimated %
│   └── (to come) LoadCell/, Buttons/, Storage/
└── test/                 # (to come) unit tests (pio test -e native)
```

Rule of thumb: **`lib/Logic` decides, `src/app` acts, `src/console`
talks.** The logic never touches pins; the hardware layer never decides.
Replacing the simulated tension with the real load cell, or the keys with
wired buttons, only changes `main.cpp` / `src/app` / `src/console`.

## Main program

```
pio run -e sentinel -t upload -t monitor
```
Version 0.1, simple: climb (feed 5 turns when rope is pulled), lower (cam
PID on a simulated tension), simulated fall and resume. Guide:
`docs/MAIN_PROGRAM.md`.

## Bench tests

Each one is its own environment; it replaces the main firmware on the board.

| Command | Tests |
|---|---|
| `pio run -e bench_servos -t upload -t monitor` | **both servos, keyboard control (preferred)** — guide: `docs/bench/servo_tester.md` |
| `pio run -e bench_servo_cam -t upload -t monitor` | Parallax Standard servo (cam), GPIO 26 (older line-command test) |
| `pio run -e bench_servo_pawl -t upload -t monitor` | DF9GMS servo (pawl), GPIO 27 (older line-command test) |
| `pio run -e bench_motor -t upload -t monitor` | GM25-370 motor via SparkFun TB6612FNG + encoder, keyboard control — guide: `docs/bench/motor_tester.md` |
| `pio run -e bench_system -t upload -t monitor` | both servos + motor at the same time, battery voltage and sag, brown-out counter — guide: `docs/bench/system_tester.md` |
| `pio run -e sentinel -t upload -t monitor` | main program — guide: `docs/MAIN_PROGRAM.md` |

`bench_servos` shows its keys on screen. In the other tests, send `?` for the command list.
Test actuators unmounted (servo horns free, motor without wheel) first.


constexpr uint32_t ENC_COUNTS_PER_OUTPUT_REV = 920;