# Sentinel — rules for Claude Code

Sentinel is an electric, automatic assisted-braking belay device ("electric
Grigri") built on an ESP32-WROOM-32D (C++ / PlatformIO, firmware in
`firmware/`). Master's Thesis project (NTNU Trondheim, Erasmus from UPC),
supervised by Amund Skavhaug. The owner talks in Catalan; code, comments and
docs are written in English.

## 1. Read before acting

Before any code or system change (firmware, wiring, build config, project
structure, ...), read:

- `SENTINEL_PROJECT_OVERVIEW.md` — the authoritative project summary
  (hardware, decisions, open items, safety principles). If it conflicts with
  any other document, the overview wins.
- `docs/DEV_LOG.md` — history of decisions and changes.
- The relevant files under `docs/` (e.g. `docs/hardware/pinout.md`).

## 2. Keep the overview and the log current

After any task that changes the project:

- Update `SENTINEL_PROJECT_OVERVIEW.md` if anything it describes changed
  (hardware, pins, decisions, open items, firmware structure, status) and
  bump its "Last updated" line. It must always reflect the current state.
- Append an entry to `docs/DEV_LOG.md`: date, what changed and why, follow-ups.

Never end a task that changed the project without doing both.

## 3. Ask before deciding

On ambiguity, missing information, or a choice between valid design options
(pin assignments, control algorithms, libraries, mechanical trade-offs),
stop and ask the owner. Never invent safety-related thresholds, timings or
behaviours (fall detection, max tension, motor limits): propose and confirm.
Items tagged [OPEN] or [ASSUMED] in the overview need the owner's decision.

## 4. Documentation layout

- `docs/` — engineering documentation that is not the thesis: dev log,
  pinout/wiring, datasheets, bench measurements.
- `thesis/` — only the LaTeX Master's Thesis and the project proposal. No
  thesis chapters elsewhere, no non-thesis docs here.
- `firmware/` — PlatformIO project (`firmware/figures/` holds hardware photos).
- `CAD/` — local only, ignored by git.

## 5. Git

The agent commits and pushes (allowed by the owner, 2026-12-27). After every
significant change, once the overview and the dev log are updated, commit
with a clear message and push to `origin` (GitHub). Stage explicit paths
(`firmware/`, `docs/`, `thesis/`, the overview, the agent rules, ...),
never everything blindly: do not commit personal notes, editor state
(`.obsidian/workspace.json`), downloaded reference files or anything that
may contain secrets. Never rewrite history (`--force`, `reset --hard` on
pushed commits) without asking.

## 6. Keep agent rules in sync

`CLAUDE.md` (Claude Code) and `.cursorrules` (Cursor) contain the same rules.
When one changes, apply the same change to the other.

## 7. Thesis PDF

Do not compile the LaTeX thesis to PDF unless strictly needed to verify a
structural change, and then use the lightest check possible.

## Firmware commands

Run from `firmware/` (PlatformIO CLI: `~/.platformio/penv/Scripts/pio.exe`):

- Build everything: `pio run -e sentinel -e bench_servos -e bench_servo_cam -e bench_servo_pawl -e bench_motor -e bench_system`
- Bench test on the board: `pio run -e bench_servos -t upload -t monitor`
- Detected boards: `pio device list` (board is a CP210x, usually COM4)

Always build the affected environments after changing firmware code.
