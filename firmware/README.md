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
│   ├── main.cpp          # main firmware (skeleton for now)
│   ├── app/              # (to come) state machine, control task, safety
│   ├── console/          # (to come) serial debug / calibration console
│   └── bench/            # bench test programs, excluded from the main build
├── lib/                  # one folder per hardware module
│   ├── ServoPwm/         # 50 Hz servo on LEDC
│   ├── Motor/            # TB6612FNG channel: PWM + direction + standby, coast, brake
│   ├── MotorEncoder/     # hall quadrature encoder, x4, interrupts
│   └── (to come) LoadCell/, Battery/, Storage/, Logic/
└── test/                 # (to come) unit tests (pio test -e native)
```

## Bench tests

Each one is its own environment; it replaces the main firmware on the board.

| Command | Tests |
|---|---|
| `pio run -e bench_servos -t upload -t monitor` | **both servos, keyboard control (preferred)** — guide: `docs/bench/servo_tester.md` |
| `pio run -e bench_servo_cam -t upload -t monitor` | Parallax Standard servo (cam), GPIO 26 (older line-command test) |
| `pio run -e bench_servo_pawl -t upload -t monitor` | DF9GMS servo (pawl), GPIO 27 (older line-command test) |
| `pio run -e bench_motor -t upload -t monitor` | GM25-370 motor via SparkFun TB6612FNG + encoder, keyboard control — guide: `docs/bench/motor_tester.md` |
| `pio run -e sentinel -t upload` | main firmware |

`bench_servos` shows its keys on screen. In the other tests, send `?` for the command list.
Test actuators unmounted (servo horns free, motor without wheel) first.
