# Sentinel

Sentinel is an electric, automatic assisted-braking belay device ("electric
Grigri") built around an ESP32. A DC gear motor with an encoder drives a
V-groove wheel that pays out and takes in rope, a servo-positioned cam clamps
the rope in a fall, a spring-engaged pawl and ratchet lock the wheel, and a
load cell measures rope tension.

Master's Thesis project (NTNU Trondheim, Erasmus from UPC), supervised by
Amund Skavhaug. Experimental prototype — not for loading with a person.

**Project summary and current state:** [`SENTINEL_PROJECT_OVERVIEW.md`](SENTINEL_PROJECT_OVERVIEW.md)
(the reference document; it is updated whenever the project changes).

## Repository structure

- `firmware/` — ESP32 firmware (PlatformIO). See `firmware/README.md`.
- `thesis/` — the Master's Thesis and project proposal (LaTeX).
- `docs/` — engineering documentation (not the thesis).
  - `docs/hardware/pinout.md` — ESP32 pin assignment and wiring.
  - `docs/DEV_LOG.md` — running history of decisions and changes.
- `CLAUDE.md` / `.cursorrules` — rules for AI coding agents (same content).
- `CAD/` — mechanical CAD (local only, not tracked in git).

## Firmware quick start

```bash
cd firmware
pio run -e bench_servo_cam -t upload -t monitor
```

Or open `Sentinel.code-workspace` in VS Code with the PlatformIO extension.
