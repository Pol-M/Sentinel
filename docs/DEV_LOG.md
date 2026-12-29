# Sentinel — Development Log

This log is the running history of decisions and changes made to the
Sentinel project (firmware, hardware, tooling, and documentation
structure). Every task that changes the project must append an entry here.

## Format

Each entry should include:

- **Date**
- **Summary** — what changed.
- **Rationale** — why it changed.
- **Follow-ups** — open questions or next steps, if any.

---

## 2026-08-23 — Initial repository and environment setup

**Summary:**
- Added `.cursorrules` at the repository root, encoding the project's
  operating rules for AI agent sessions: read `docs/` and `docs/DEV_LOG.md`
  before acting, log every change here, ask before resolving ambiguity, and
  respect the `docs/` vs `docs/thesis/` documentation split.
- Initialized the PlatformIO project for an ESP32 target via
  `pio project init --board esp32dev`, producing `platformio.ini`
  (`platform = espressif32`, `board = esp32dev`, `framework = arduino`) and
  the standard `src/`, `include/`, `lib/`, `test/` folders.
- Added a minimal `src/main.cpp` stub (`setup()` starts `Serial` at
  115200 baud, `loop()` empty) as a placeholder — no sensor/motor logic
  yet.
- Added a `.gitignore` covering PlatformIO build artifacts (`.pio/`) and
  common editor/build noise.
- Created the documentation structure: `docs/` for technical
  specs/pinouts/datasheets, and `docs/thesis/` reserved exclusively for
  the LaTeX Master's Thesis documents.
- Wrote the first thesis document, `docs/thesis/01_Project_Proposal.tex`,
  covering the project proposal (introduction, objectives, justification,
  scope, requirements, expected contributions).

**Rationale:**
Establish a clean, documented starting point for the Sentinel Master's
Thesis project (NTNU Trondheim, supervisor Amund Skavhaug) before any
sensor/actuator/control code is written, so that all subsequent design
decisions are traceable.

**Follow-ups:**
- No hardware pinout or wiring decisions have been made yet (encoder, load
  cell, IMU, motor driver) — to be documented in `docs/` once decided.
- No git repository has been initialized yet in this workspace.
- `main.cpp` contains no real application logic yet.

---

## 2026-08-23 — Git repository initialized; thesis proposal compiled to PDF

**Summary:**
- Ran `git init` in the repository root. Local git identity was already
  configured globally (`Pol-M` / `polmfillat@gmail.com`); no config was
  changed. No commit has been made yet — all files are currently untracked,
  pending the user's decision on what/when to commit.
- Compiled `docs/thesis/01_Project_Proposal.tex` to PDF using the
  locally installed MiKTeX `pdflatex` (`pdflatex -interaction=nonstopmode
  -output-directory=docs/thesis docs/thesis/01_Project_Proposal.tex`).
  Produced `docs/thesis/01_Project_Proposal.pdf` (4 pages). Two minor
  "Overfull \hbox" warnings were reported (a few points of line overflow
  in the Requirements list items) — cosmetic only, not build-breaking.
- Extended `.gitignore` with LaTeX intermediate build artifacts
  (`*.aux`, `*.log`, `*.out`, `*.toc`, `*.lof`, `*.lot`, `*.fls`,
  `*.fdb_latexmk`, `*.synctex.gz`, `*.bbl`, `*.blg`) so only the source
  `.tex` and the compiled `.pdf` are tracked, not the compiler scratch
  files.

**Rationale:**
Enable version control for the project and provide a distributable PDF of
the first thesis chapter without polluting the repository with LaTeX
compiler intermediate files.

**Follow-ups:**
- No commit has been made yet; awaiting user confirmation on commit
  scope/message.
- The `CAD/` folder contains a large binary `.zip` (~6 MB) and SolidWorks
  files — worth revisiting whether these should be tracked directly, kept
  out of git, or handled via Git LFS once the repository grows.

---

## 2026-08-25 — Petzl GriGri reference image added to project proposal

**Summary:**
- Added a new `docs/thesis/figures/` asset folder and placed a Petzl
  GriGri CAD reference render there
  (`docs/thesis/figures/petzl_grigri_reference.png`, supplied by the
  user).
- Updated `docs/thesis/01_Project_Proposal.tex` (Introduction section) to
  include this image as a numbered figure (`fig:petzl_grigri`), with a
  paragraph explaining that Sentinel's rope-gripping mechanism will use
  the GriGri's camming/pinching mechanical layout as an initial design
  reference/baseline, to be extended with motor actuation for autonomous
  slack management and braking.
- Recompiled the PDF (two `pdflatex` passes, to resolve the figure
  cross-reference). Output is now 5 pages
  (`docs/thesis/01_Project_Proposal.pdf`), no warnings besides the two
  pre-existing cosmetic overfull-hbox line-wrap warnings.

**Rationale:**
Document the mechanical design inspiration explicitly in the proposal, as
requested, so the thesis proposal makes clear which parts of the design
are novel (sensing, automation, motorized control) versus adapted from an
existing proven mechanism (the GriGri's braking cam).

**Follow-ups:**
- Confirm with supervisor whether direct visual/mechanical reference to a
  commercial product (Petzl GriGri) requires an explicit citation/attribution
  in the final thesis (currently just captioned informally).
- No commit has been made yet.

---

## 2026-08-25 — Fixed figure placement drifting past following paragraph

**Summary:**
- The Petzl GriGri figure (placed with `[h!]`) was being floated by LaTeX
  to the top of the next page because it didn't fit in the remaining space
  at that point in the text — the compiler log showed `` `!h' float
  specifier changed to `!ht' ``. This pushed the figure visually after the
  next paragraph's text instead of between the two paragraphs as intended
  in the source.
- Added the `float` package and changed the figure environment from
  `\begin{figure}[h!]` to `\begin{figure}[H]` in
  `docs/thesis/01_Project_Proposal.tex`, forcing strict "print exactly
  here" placement.
- Recompiled: no more float-specifier warning; the figure now renders
  immediately after the "...manage slack." paragraph and before the
  "Sentinel proposes a fully automated..." paragraph, matching source
  order.

**Rationale:**
Default LaTeX float placement (`h`, `t`, `b`, `p`) is only a suggestion and
LaTeX will reorder floats relative to surrounding text when they don't
fit; for a short, sequential document like this proposal, exact
in-place figure ordering is more important than optimal page-fill
heuristics.

**Follow-ups:**
- No commit has been made yet.

---

## 2026-08-27 (3) — Phase 1 sketches combined into side-by-side subfigures

**Summary:**
- Merged the two separate Phase 1 sketch figures in
  `chapters/03_technical_design.tex` into a single `figure` environment
  with two `subfigure` blocks (idle/annotated view and actuated view),
  side by side at `0.48\textwidth` each. One main caption
  (`fig:sentinel_v1_sketches`) plus subcaptions (a) and (b) for each
  image (`fig:sentinel_v1`, `fig:sentinel_v1_actuant`).
- Updated the section intro text to reference the combined figure and
  both subfigures explicitly.
- Recompiled successfully (two `pdflatex` passes).

**Rationale:**
Save vertical space and present the two related Phase 1 sketches as a
single logical figure, following standard academic figure/subfigure
convention (already supported by `subcaption` in `ntnuthesis`).

**Follow-ups:**
- No commit has been made yet.

---

## 2026-08-27 (2) — Figure 1 caption fixed, Phase 1 design sketch added, project name origin documented

**Summary:**
- Fixed the caption of Figure 1 (`fig:petzl_grigri`) in
  `chapters/01_introduction.tex` to explicitly state that it is the Petzl
  GriGri, with the CAD model obtained from GrabCAD, cited with the
  numbered bibliography reference (`Petzl GriGri mechanical assembly. CAD
  model obtained from the GrabCAD model repository~\cite{...}`).
- Added a new `\section{Conceptual Design Sketch (Phase 1)}` to
  `chapters/03_technical_design.tex`, including the user-provided Phase 1
  hand sketch (`figures/Sentinel v1 actuant.jpg`) with an explanation of
  each function it depicts: rope-acceleration encoder, a load pin in the
  pinching lever's pivot axle (measuring climbing-side rope tension to
  determine when the brake can safely be released, tying back to
  \cref{sec:fr-post-fall}), a fail-safe spring (tying back to
  \cref{sec:fr-failsafe}), an actuation servo, cover axles and a
  carabiner hole, an electronics accommodation volume, and a
  position-sensing potentiometer in the pinching mechanism. Confirmed
  `\includegraphics` works correctly with the space in the source
  filename (no renaming needed).
- Added a short paragraph at the start of `chapters/01_introduction.tex`
  (before the Background section) explaining the origin of the project
  name: derived from the Old Italian word *sentinella* (a
  person/thing tasked with watching over, protecting, and alerting
  others of danger), framed as exactly what the device does for a
  climber.
- Recompiled the full document twice; no errors, no undefined
  references, only the same pre-existing cosmetic warnings.

**Rationale:**
Make the GrabCAD figure's provenance unambiguous, document the Phase 1
mechanical concept sketch and its functional rationale while the
reasoning is still fresh, and give the reader context for the project's
name early in the Introduction.

**Follow-ups:**
- The second sketch the user added (`figures/Sentinel v1.jpg`) has not
  yet been used anywhere in the report — revisit if/when relevant.
- No commit has been made yet.

---

## 2026-08-27 — Thesis Introduction rewritten (GriGri rationale) and remaining chapters scaffolded

**Summary:**
- Rewrote the GrabCAD/Petzl GriGri paragraph in `chapters/01_introduction.tex`
  (Background section) to explain the actual rationale: the Petzl GriGri
  was chosen as a mechanical reference specifically because it already
  has a mechanism with moving parts (a camming/pinching lever) that is
  plausible to turn into a mechatronic system, and a **free** 3D CAD
  model of it was sourced from GrabCAD to study its layout. Added the
  GriGri reference photo as a numbered, captioned figure
  (`figures/petzl_grigri_reference.png`, copied in from the short
  proposal's figures folder) right after this paragraph, using `[H]`
  strict placement (added `\usepackage{float}` to the main file) to avoid
  the same float-drift issue fixed earlier in the short proposal.
- Added `\section{Non-Functional Requirements}` to
  `chapters/02_functional_requirements.tex` with three initial candidate
  non-functional requirements: reliability/safety-critical performance
  (bounded worst-case reaction latency, fail-safe degradation), real-time
  responsiveness (firm deadlines for sensing/actuation), and usability/
  ergonomics (no extra training vs. conventional belay devices, clear
  feedback). Flagged as non-exhaustive/expected to grow.
- Created all remaining chapters from the NTNU thesis-template's
  "Development Project" structure as empty placeholders (heading + a
  `%` TODO comment only, no body text), added new chapter files:
  - `chapters/03_technical_design.tex`
  - `chapters/04_development_process.tex`
  - `chapters/05_implementation.tex`
  - `chapters/06_deployment.tex`
  - `chapters/07_testing_and_user_feedback.tex`
  - `chapters/08_discussion.tex`
  - `chapters/09_conclusion.tex`
  (Bibliography already existed as the unnumbered closing chapter via
  `\printbibliography`.) `\input`s for all seven were added to
  `MasterThesis_PolMasFillat.tex` between the Functional Requirements
  chapter and the Bibliography.
- Updated the "Report Structure" section in the Introduction to describe
  this actual chapter list (Technical Design, Development Process,
  Implementation, Deployment, Testing and User Feedback, Discussion,
  Conclusion), noting that all chapters beyond Introduction and
  Requirements are currently empty placeholders.
- Fixed an unrelated pre-existing typo in the Abstract ("theregulatory"
  -> "the regulatory").
- Recompiled the full document (`pdflatex` -> `biber` -> `pdflatex` x2):
  now 31 pages, no errors (only pre-existing cosmetic overfull-hbox
  warnings). Table of contents verified to match the requested chapter
  structure exactly.

**Rationale:**
Align the Background section's wording with the actual design reasoning
(GriGri chosen for its moving-parts mechanism being mechatronic-friendly,
not just "a commercial device"), and scaffold the full thesis chapter
structure now so that future work sessions can fill in one chapter at a
time without needing to restructure the document later.

**Follow-ups:**
- All seven new chapters are empty and need to be written as the project
  progresses (mechanical/electrical/software design, development process,
  implementation details, deployment, testing, discussion, conclusion).
- Verify/update the GrabCAD bibliography entry's author and date fields
  (still unconfirmed, see earlier entry).
- No commit has been made yet.

---

## 2026-08-25 — Long-form Master's Thesis document established

**Summary:**
- Created a new, scalable long-form thesis document, separate from the
  short project proposal (`01_Project_Proposal.tex`), in a new subfolder:
  `docs/thesis/Master Thesis/`.
- Two decisions were explicitly confirmed with the user before creating
  files (per the "ask before acting on ambiguity" rule), since the
  request itself contained conflicting/optional guidance:
  1. **File location**: `docs/thesis/Master Thesis/MasterThesis_PolMasFillat.tex`
     (subfolder), rather than directly in `docs/thesis/`.
  2. **Document class**: the community `ntnuthesis` LaTeX class (CC-BY
     CoPCSE@NTNU, based on the standard `report` class), rather than
     plain `report` or `book`. This is **not an official NTNU
     requirement** — it is a widely used, unofficial community template
     (see `https://github.com/COPCSE-NTNU/thesis-NTNU`). The official NTNU
     cover page (with university logo), if required for the final
     hand-in, should be obtained from Innsida and swapped in for the
     custom title page used here.
- Vendored `ntnuthesis.cls` directly into the project
  (`docs/thesis/Master Thesis/ntnuthesis.cls`), downloaded from the
  CoPCSE-NTNU GitHub repository, so the thesis is self-contained and does
  not depend on Overleaf.
- Structured the thesis as a main file
  (`MasterThesis_PolMasFillat.tex`) that `\input`s per-chapter files from
  a `chapters/` subfolder, so future chapters can be added incrementally
  without bloating a single file:
  - `chapters/01_introduction.tex` — `\chapter{Introduction}` with the
    required sections: Background, Project Area, Narrowing, Principal
    Objectives, Secondary Objectives, Research Questions, Limitations,
    Contributions, Report Structure, and Report Tools (with AI Tools,
    CAD Tools, LaTeX/Documentation Tools, and Software Development
    Environments as subsections).
  - `chapters/02_functional_requirements.tex` — `\chapter{Functional
    Requirements}` covering: Climbing Mechanics & Slack Management,
    Post-Fall State Detection, Operational Modes & Remote Control,
    Battery Management & Safety Protocols, and the critical Fail-Safe
    Mechanical Override (automatic lock on power loss + manual override
    lever).
- Per the request, all hardware is described functionally throughout
  (e.g. "embedded microcontroller", "rope-movement and tension sensing",
  "motor-driven mechanism", "wireless remote control") — no specific
  chip/board/sensor models are named. Component selection is deferred to
  future dedicated chapters.
- Added `docs/thesis/Master Thesis/references.bib` with a `biblatex`
  entry (`grabcad_petzl_grigri`) citing the Petzl GriGri CAD model from
  GrabCAD (`https://grabcad.com/library/petzl_grigri_dummy-1`), cited in
  the Introduction's Background section where the mechanical design
  reference is introduced. **Note:** the GrabCAD page could not be
  fetched to verify the uploader's name/upload date (blocked by the
  site), so the `year` field was intentionally omitted and a `note` flags
  this entry as needing verification — please check the page and update
  the entry.
- Compiled successfully end-to-end: `pdflatex` → `biber` → `pdflatex` ×2,
  producing `MasterThesis_PolMasFillat.pdf` (15 pages). No errors; only
  cosmetic overfull-hbox line-wrap warnings and harmless notices from
  unused class features (`gnuplottex` shell-escape, `datatool` dialect
  support) remain.
- Extended `.gitignore` with `*.bcf` and `*.run.xml` (additional
  biber/biblatex intermediate files produced by this document).

**Rationale:**
Separate the short, already-complete project proposal from the
long-form thesis report that will grow throughout the semester, using a
modular chapter structure and a class well-suited to long academic
documents (chapter-level structuring, bibliography support, custom
headers). Abstracting hardware descriptions keeps the Introduction and
Functional Requirements chapters valid even as concrete component
choices change during the design phase.

**Follow-ups:**
- Verify/update the GrabCAD bibliography entry's author and date fields.
- Confirm with the supervisor whether the official NTNU title page
  (from Innsida) is required, and if so replace the custom title page in
  `MasterThesis_PolMasFillat.tex` with it before any hand-in.
- Future chapters (state of the art / literature review, regulatory and
  safety analysis, system design, software architecture, testing and
  results, discussion, conclusion) should be added as new files under
  `chapters/` and `\input` from the main file, with each addition logged
  here.
- No commit has been made yet.

---

## 2026-08-27 (3) — Pushed to GitHub (`Pol-M/Sentinel`)

**Summary:**
- Extended `.gitignore`: added common OS/editor noise (`.DS_Store`,
  `Thumbs.db`, `*.swp`), excluded all thesis figure asset folders
  (`docs/**/figures/`) from version control (the `.tex` sources and
  compiled PDFs remain tracked), and excluded the `CAD/` folder entirely
  (per user decision — it holds ~12 MB of third-party Petzl GriGri
  SolidWorks reference files/archives, kept local-only rather than
  versioned; this resolves the open question flagged in the
  2026-08-23 entry).
- Added a simple root `README.md` describing the project, repository
  layout, firmware build instructions (PlatformIO), and current status.
- Added a `origin` remote pointing at the user-created GitHub repository
  `https://github.com/Pol-M/Sentinel.git`.
- Made the first commit (`093c6b2`, root commit) containing the firmware
  skeleton, `docs/` (thesis `.tex` sources + compiled PDFs, excluding
  figures), `.cursorrules`, `.gitignore`, and `README.md`, then pushed
  `master` to `origin` with upstream tracking set up.

**Rationale:**
Get the project under remote version control on GitHub as requested,
while keeping the repository lean by excluding large binary assets
(thesis figure images, third-party CAD reference files) that don't need
version history, per explicit user confirmation on the CAD folder.

**Follow-ups:**
- Figures and CAD files exist only locally now — consider a backup
  strategy for them outside of git if not already covered elsewhere.
- Verify/update the GrabCAD bibliography entry's author and date fields
  (still open from earlier).
- Confirm with the supervisor whether the official NTNU title page is
  required for the final hand-in (still open from earlier).
- This DEV_LOG entry itself was written locally but not committed/pushed
  by the agent — see rule change below; the user commits/pushes it
  themselves.

---

## 2026-08-27 (4) — Agent rules: no git commits/pushes, no PDF compiles by the agent

**Summary:**
- Added two new rules to `.cursorrules`:
  - **Rule 5**: the agent must not run `git add` / `git commit` / `git
    push` — the user handles all staging, committing, and pushing
    themselves. Read-only git commands (`status`, `diff`, `log`, etc.)
    are still fine.
  - **Rule 6**: the agent must not compile the LaTeX thesis to PDF
    (`pdflatex`/`biber`/etc.) unless strictly necessary to verify a
    change actually compiles — the user exports PDFs themselves
    otherwise.

**Rationale:**
The user wants full manual control over version-control history and over
when/how the thesis PDF is (re)generated, rather than having the agent do
either automatically as a side effect of other tasks.

**Follow-ups:**
- None.

---

## 2026-09-01 — Introduction chapter restructured (figures, problem area, narrowing)

**Summary:**
- Fixed excessive vertical gap after Figure~1.1 by reducing `\intextsep`
  locally and cancelling the bottom float padding.
- Shortened Figure~1.1 and Figure~1.2 captions; removed inline web links.
  Added bibliography entries for the three introduction images and a
  cross-reference to `\cref{ch:references}` with `\cite{...}`.
- Moved the human-belayer risk / automation motivation paragraph from
  Background into Problem Area.
- Rewrote Narrowing as a scope-reduction section (discipline, environment,
  hardware, maturity) and removed leftover objective-style enumerate items.
- Added `\label{ch:references}` to the bibliography chapter in
  `MasterThesis_PolMasFillat.tex`.

**Rationale:**
User-requested editorial pass: clearer section roles (background vs problem
vs narrowing), shorter figure captions with sources in the references
chapter, and removal of the visual gap after the first figure.

**Follow-ups:**
- Verify the exact source URL and licence for the Adam Ondra photograph
  (`img_adam_ondra_dawn_wall` in `references.bib`) before final submission.
- Recompile the thesis PDF to confirm the Figure~1.1 spacing fix is
  satisfactory in the rendered output.

---

## 2026-09-01 (2) — Introduction figures and references line fixed

**Summary:**
- Restored Figure~1.2 as two subfigures with individual subcaptions.
- Replaced the negative float-padding hack after Figure~1.1 with a small
  positive `\vspace{0.4\baselineskip}`.
- Fixed the broken post-figure reference line: removed inline `\cite{...}`
  (which rendered as raw keys) and replaced `\cref{ch:references}` (which
  rendered as `??` on an unnumbered chapter) with
  `\hyperref[ch:references]{References}`.
- Added `\phantomsection` before the bibliography chapter label and
  `\nocite{...}` so the three image-source entries appear in References
  without inline numeric citations.

**Rationale:**
User-reported PDF issues after recompile: `??` cross-reference and raw
citation keys in the image-sources sentence.

**Follow-ups:**
- Recompile with `pdflatex` → `biber` → `pdflatex` ×2 so the three
  `\nocite` entries render in the References chapter.

---

## 2026-09-01 (3) — Objectives restored; Narrowing rewritten

**Summary:**
- Restored `Principal Objectives` and `Secondary Objectives` sections as
  they were before the earlier restructuring.
- Rewrote `Narrowing` to state problem boundary conditions (climbing
  context, environment, rope assumptions, solution maturity) linked to
  Problem Area, without repeating objective items.
- Updated Report Structure wording to mention narrowing and objectives
  again.

**Rationale:**
User clarification: narrowing and objectives are distinct sections and
both should be present.

**Follow-ups:**
- None.

---

## 2026-09-01 (4) — Contributions section rewritten in past tense

**Summary:**
- Changed the Contributions section opening from ``is expected to
  contribute'' to ``contributes the following''.
- Adjusted the prototype contribution item to past tense
  (``demonstrated'' rather than ``demonstrating that'').

**Rationale:**
User request to frame contributions as completed work, not future
expectations.

**Follow-ups:**
- None.

---

## 2026-09-01 (5) — Report Structure section reformatted

**Summary:**
- Replaced the single dense paragraph in Report Structure with a short
  intro and a numbered chapter-by-chapter list using `enumerate`.

**Rationale:**
User request for a more readable Report Structure section.

**Follow-ups:**
- None.

---

## 2026-09-01 (6) — LaTeX Workshop root-file and build configuration

**Summary:**
- Fixed `% !TEX root` in `chapters/01_introduction.tex` (was pointing to
  non-existent `MasterThesis_Poster.tex`; now points to
  `MasterThesis_PolMasFillat.tex`).
- Added `% !TEX root` magic comments to all other chapter files and to
  `01_Project_Proposal.tex`.
- Fixed missing figure in project proposal by pointing to the shared
  `Master Thesis/figures/` directory.
- Added `.vscode/settings.json` with LaTeX Workshop auto-build on save,
  subfile root detection, and a `latexmk (biber)` recipe for the thesis
  bibliography.

**Rationale:**
LaTeX Workshop was compiling the wrong document (`01_Project_Proposal.tex`)
when editing chapter files, because the root magic comment was broken and
the project proposal lacked its own `figures/` folder. This caused a
missing-image error and made chapter edits appear not to rebuild the thesis.

**Follow-ups:**
- Reload the VS Code/Cursor window after pulling these changes so the new
  `.vscode/settings.json` is picked up.

---

## 2026-09-02 — Background expanded with ABD technical review

**Summary:**
- Added `\subsection{Assisted Braking Devices}` to
  `chapters/01_introduction.tex` with technical reviews of the Petzl
  GriGri (cam-assisted), Wild Country Revo (centrifugal/inertia), and
  Mammut Smart 2.0 (geometric/passive), each with a `[htbp]` figure and
  `\cite{...}` reference.
- Added closing paragraph justifying Sentinel's GriGri-inspired cam
  mechanism as the mechanical baseline.
- Added BibTeX entries `wild_country_revo` and `mammut_smart_2` to
  `references.bib` (existing `grabcad_petzl_grigri` retained for GriGri
  CAD model).

**Rationale:**
User-requested expansion of the Background section to situate Sentinel
relative to existing commercial assisted-braking devices and to document
the mechanical design choice.

**Follow-ups:**
- Ensure figure assets exist locally under `Master Thesis/figures/`:
  `petzl_grigri_reference.png`, `wild_country_revo.png`,
  `mammut_smart_2.png` (the latter two filenames assumed; rename in
  `.tex` if local files differ).
- Recompile with `latexmk` / `biber` so new citations resolve.

---

## 2026-09-02 (2) — Background rewritten as continuous belay-device narrative

**Summary:**
- Removed the `Assisted Braking Devices` subsection and rewrote Background
  as flowing prose: figure-eight descenders (CAMP Otto), manual devices
  (Petzl Reverso), then ABDs split into geometric (Mammut Smart~2.0) and
  active/moving-parts (GriGri + Revo subfigures), ending with the GriGri
  baseline justification.
- Added BibTeX entries `camp_otto` and `petzl_reverso`.
- Integrated user-supplied figure filenames: `CAMPOtto.jpg`,
  `PetzlReverso.jpeg`, `MammutSmart2.0.png`, `WildCountryRevo.jpg`, and
  `petzl_grigri_reference.png`.

**Rationale:**
User request for natural continuity in Background rather than a formal
subsection structure, covering the full spectrum of belay devices before
motivating the GriGri-inspired Sentinel design.

**Follow-ups:**
- None.

---

## 2026-09-02 (3) — Chapter 7 Test 1 structure (weight hanging)

**Summary:**
- Replaced the Chapter~7 placeholder with a first test scaffold:
  `\section{Test 1: Weight Hanging}` containing subsections
  Introduction, Methods, Materials, Results (blank), and Discussion
  (blank).
- Describes a bench-top weight-release test to verify brake engagement
  and measure reaction time.

**Rationale:**
User request to build the testing chapter structure before filling in
measured results and analysis.

**Follow-ups:**
- Populate Results and Discussion once bench-top trials are run.
- Refine mass, drop height, and timing method when the test rig is built.

---

## 2026-09-22 — `.gitignore` cleanup; figures and shared IDE settings tracked

**Summary:**
- Rewrote `.gitignore` to keep only important excludes: PlatformIO
  (`.pio/`, `build/`, object files), OS/editor noise, LaTeX auxiliaries,
  `*-SAVE-ERROR` crash leftovers, and third-party `CAD/petzl_grigri/`.
- Stopped ignoring thesis figure assets (`docs/**/figures/`) so images
  (~11 MB) are versioned with the `.tex` sources; compiled PDFs remain
  tracked.
- Track shared Cursor/VS Code files (`.vscode/settings.json`,
  `.vscode/extensions.json`); keep machine-local IDE files ignored.
- Removed tracked junk
  `MasterThesis_PolMasFillat.bbl-SAVE-ERROR` from the repository.
- Own CAD (`CAD/Sentinel.SLDPRT`) stays tracked; GrabCAD reference stays
  local-only.

**Rationale:**
User decisions: keep figures and PDFs on GitHub for now (trim later if
the repo grows), preserve the CAD split, share LaTeX/PlatformIO IDE
settings, and drop accidental LaTeX error artifacts from remote history
going forward.

**Follow-ups:**
- Revisit ignoring large binaries (figures / CAD) if the repo approaches
  ~1 GB or clone times become painful.

---

## 2026-10-12 � English CAD design-decisions note

**Summary:**
- Added `CAD/Design_decisions_made_en.md`: English rewrite of
  `CAD/Design_decisions_made.md` (Catalan design notes).
- Same chronological content (2026-10-07 / 11 / 12), reorganized for
  clarity: wheel layout, drive options, fail-safe, rope-gap adjustment,
  bearings, lower-wheel mount, friction trade-off, open questions.
- Repeated fail-safe mentions merged; open items listed at the end.
- Original Catalan file left unchanged.

**Rationale:**
Keep a readable English twin of the CAD decision log for thesis and
supervisor use without altering the Catalan working notes.

**Follow-ups:**
- None for this doc task; mechanical open items remain in the new file.

---

## 2026-10-12 � Compacted English CAD design-decisions note

**Summary:**
- Rewrote `CAD/Design_decisions_made_en.md` as a short agenda-style
  decision log (bullet decisions by date + open items), not a long
  explanation.

**Rationale:**
User wants a compact resume of CAD choices for later thesis writing.

**Follow-ups:**
- None.

---

## 2026-12-03 — CAD folder removed from git; firmware readiness check

**Summary:**
- `.gitignore`: whole `CAD/` folder is now ignored (replaces the old
  `CAD/petzl_grigri/` rule); added Python cache ignores for the thesis
  calculation scripts.
- `CAD/Sentinel.SLDPRT` removed from the git index with
  `git rm --cached` (file kept locally). It remains in past commits.
- Verified the PlatformIO toolchain: PlatformIO Core 6.2.0,
  `espressif32@6.9.0`; the `esp32dev` skeleton builds successfully.
  No board was connected, so upload/monitor were not tested.

**Rationale:**
User decision: CAD files (≈400 MB, SolidWorks binaries) stay local-only;
the repository holds firmware and documentation.

**Follow-ups:**
- Choose the final board (ESP32-WROOM-32D vs ESP32-S3) and update
  `platformio.ini`.
- Agree on the firmware folder structure before writing modules.
- `README.md` and `.cursorrules` still describe an encoder + IMU + BLDC
  design that no longer matches `SENTINEL_PROJECT_OVERVIEW.md`.

---

## 2026-12-03 — Firmware moved to `firmware/`; first bench tests

**Summary:**
- PlatformIO project (`platformio.ini`, `src/`, `include/`, `lib/`,
  `test/`) moved into `firmware/`. Added `Sentinel.code-workspace` so VS Code
  shows the repo root and the PlatformIO project together.
- Board decided: ESP32-WROOM-32D DevKit (38-pin, USB-C). Pin map in
  `firmware/include/pins.h` and `docs/hardware/pinout.md`.
- Servo roles confirmed: Parallax = cam, SG90 = pawl. The GM25-370 motor
  has a hall quadrature encoder.
- New modules: `lib/ServoPwm`, `lib/Motor` (L298N), `lib/MotorEncoder`.
  New `include/config.h` for constants and calibration values.
- Bench test environments: `bench_servo_cam`, `bench_servo_pawl`,
  `bench_motor` (serial-command driven). All envs compile.
- Platform pinned to `espressif32@6.9.0` (Arduino core 2.x).
- `README.md`, `.cursorrules` updated to match the overview; the overview is
  now authoritative and must be updated on every project change.

**Rationale:**
Keep firmware isolated from thesis/CAD; test each actuator alone before
integrating.

**Follow-ups:**
- Run the bench tests on hardware; record servo end points and encoder
  counts per output revolution in `config.h`.
- Add a 10 kΩ pull-down on L298N ENA.
- Choose an HX711 library when the load cell arrives.

---

## 2026-12-03 — Pawl servo changed to DFRobot DF9GMS

**Summary:**
- The pawl servo is a DFRobot DF9GMS micro servo instead of the SG90.
  Updated overview, pinout, `pins.h`, `config.h`, `platformio.ini`,
  firmware README and the `bench_servo_pawl` test.
- `SERVO_PAWL_CAL` nominal mapping set to 500–2500 µs for 0–180°
  [ASSUMED]; safe limits unchanged at 1000–2000 µs.

**Rationale:** owner's hardware choice.

**Follow-ups:**
- Check the DF9GMS datasheet (torque, pulse range) and record the real
  end points from the bench test.

---

## 2026-12-03 — Servo bench: limit feedback on `+`/`-`

**Summary:** `+`/`-` in the servo bench now accept a step (`- 5`, `+ 50`)
and print a message when the pulse is already at `min`/`max`. Previously
they were silently clamped, which looked like the command did nothing.

**Rationale:** confusion during the first DF9GMS bench test.

**Follow-ups:** none.

---

## 2026-12-03 — Agent rules moved from `.cursorrules` to `CLAUDE.md`

**Summary:** The project now uses Claude Code instead of Cursor. The rules
from `.cursorrules` were moved to `CLAUDE.md`, which Claude Code loads
automatically, and `.cursorrules` was deleted. Content is the same rules,
plus firmware build/upload commands and the rule not to invent
safety-related thresholds.

**Rationale:** owner request; `.cursorrules` is only read by Cursor.

**Follow-ups:** none.

---

## 2026-12-03 — Thesis moved to `thesis/`; `.cursorrules` restored

**Summary:**
- Owner moved the thesis from `docs/thesis/` to `thesis/` at the repo root,
  and the board photo to `firmware/figures/`. References updated in
  `CLAUDE.md`, `README.md`, `docs/hardware/pinout.md` and the overview.
- `.cursorrules` restored as a copy of `CLAUDE.md` (in case Cursor is used
  again); both files now carry a rule to keep them in sync.
- `docs/` now holds only non-thesis engineering docs (dev log, pinout).

**Rationale:** owner's choice of layout; keep rules usable from both tools.

**Follow-ups:** none.

---

## 2026-12-03 — Firmware behaviour design started (`docs/FIRMWARE_LOGIC.md`)

**Summary:**
- New `docs/FIRMWARE_LOGIC.md`: requirements from thesis ch. 02, I/O, the
  proposed state machine (BOOT, SELF_CHECK, IDLE, CLIMB, HOLD, LOWER,
  FAULT), lead-climbing logic, wired UI, proposed UI pins, bench-test plan
  and a dated question/answer log.
- Owner decisions: lead + top-rope (lead first); device on the ground;
  wired buttons Mode/Start, Lower (held), Stop/lock; LEDs (+ buzzer if
  available); cam open while climbing, closed on fall (to validate);
  resume after a fall by button in v1. Wireless remote = future work.
- Overview §4 updated with these decisions.

**Rationale:** agree the program logic before writing the main firmware.

**Follow-ups:**
- Open questions Q5, Q9, Q10, Q11, Q14, Q15, Q16 in the logic document.
- Thesis text to align: FR §2.3 says "mounted on the anchor point" (device
  is on the ground) and mentions a "pull rope" remote button.

---

## 2026-12-04 — Motor driver BTS7960; single DFR0379 buck

**Summary:**
- Motor driver changed from L298N to **BTS7960 (IBT-2)**. `lib/Motor`
  rewritten: RPWM/LPWM PWM (LEDC ch 4/5, 20 kHz, 10 bit) + common enable.
  Pins reused: RPWM 25, LPWM 33, EN (R_EN+L_EN) 32. Current sense
  R_IS+L_IS planned on GPIO 34 (ADC1). `pins.h`, `config.h`, `main.cpp`,
  `bench_motor` updated; all four envs build.
- Regulator: one **DFRobot DFR0379** (LM2596 adjustable buck, 3 A, display)
  feeds ESP32 and both servos at 5.0 V (was two D24V22F5).
- Docs updated: overview (hardware table, pins, power budget, open items),
  `docs/hardware/pinout.md` (pins + power section), `FIRMWARE_LOGIC.md`
  (I/O table, UI pin proposal moved off GPIO 34), firmware README.

**Rationale:** hardware available in the lab. The BTS7960 has a much
smaller voltage drop than the L298N and provides current sensing.

**Follow-ups:**
- Set the DFR0379 to 5.0 V before connecting the ESP32.
- Verify BTS7960 module logic VCC (3.3 V vs 5 V) and the `IS` voltage range
  before wiring GPIO 34.
- Watch for ESP32 brown-outs with servos on the shared rail; add ≈ 1000 µF.
- Motor bench test not yet run on hardware.

---

## 2026-12-06 — Motor driver is a TB6612FNG (not BTS7960); bench wiring guide

**Summary:**
- Correction: the driver available is a **TB6612FNG**, not a BTS7960.
  `lib/Motor` rewritten for it (PWMA + AIN1/AIN2 + STBY; brake = IN1=IN2=H,
  coast = IN1=IN2=L + standby). Pins: PWMA 25, AIN1 33, AIN2 32, **STBY 23**
  (new, 10 k pull-down). GPIO 34 free again; UI pin proposal in
  `FIRMWARE_LOGIC.md` moved back (Mode/Start → 34). One LEDC channel (4),
  20 kHz. All envs build.
- New `docs/hardware/bench_wiring.md`: setting the DFR0379 to 5 V, servo
  test, motor+encoder test, full 12 V setup, battery state-of-charge check
  and charging procedure.
- Overview, pinout, firmware README, logic doc updated.

**Rationale:** owner corrected the hardware list.

**Follow-ups:**
- TB6612FNG is 1.2 A continuous / 3.2 A peak per channel: check the
  GM25-370 stall current; parallel channels A+B if needed.
- VM max 13.5 V: never run with the battery on charge.
- No current sensing any more: stall detection must use the encoder.
- Measure the battery resting voltage before the first motor test.

---

## 2026-12-06 — New two-servo tester (`bench_servos`)

**Summary:**
- New `firmware/src/bench/servo_tester.cpp`, env `bench_servos`
  (`monitor_echo = no`). Both servos on one screen, single-key control:
  TAB select, SPACE on/off, arrows (or a/d, w/s) move / change step,
  n/m mark MIN/MAX, `,`/`.` go to marks, g sweep between marks, number +
  Enter go to a pulse, x all off, r redraw. ANSI-drawn panel with a
  position bar and ready-to-copy `ServoCal` lines for `config.h`.
- Movement limited only to the absolute 500–2500 µs range; the `config.h`
  limits are displayed, not enforced (the old soft limits blocked +/- and
  confused the test).
- User guide `docs/bench/servo_tester.md`. Firmware README, bench wiring
  guide, overview (rev. 8), CLAUDE.md/.cursorrules build commands updated.
  All five envs build; the new one without warnings.

**Rationale:** the line-command interface of `bench_servo_cam/pawl` was hard
to use (owner feedback).

**Follow-ups:**
- Not yet run on hardware: check that arrow keys and the ANSI panel work in
  the owner's terminal (fallback keys a/d, w/s exist).
- Record the measured end points in `config.h` and the overview.
- Decide whether to delete the old one-servo tests.

---

## 2026-12-06 — Cam servo is continuous rotation; servo tester updated

**Summary:**
- Owner found on the bench that the Parallax cam servo is a
  **continuous-rotation** servo: the pulse sets speed/direction, not
  position, and it has no position feedback. The overview listed it as the
  positional Standard Servo #900-00005 (wrong).
- `config.h`: `SERVO_CAM_CAL` replaced by `ServoCrCal SERVO_CAM_CR =
  {usStop 1500, usFullCw 1300, usFullCcw 1700}` [ASSUMED, datasheet].
- `bench_servos` now treats the CAM as continuous: arrows change speed,
  panel shows speed % and CW/CCW relative to the stop point, `c` = stop,
  `n` = mark this pulse as the stop point, `g` = 1 s timed run, range
  1200–1800 µs, switches ON at the stop pulse, stops when deselected (TAB).
  PAWL (DF9GMS) unchanged (positional, MIN/MAX marks, sweep).
- `servo_cam.cpp` (old test) uses the CR values. pins.h, pinout.md,
  overview (rev. 9), FIRMWARE_LOGIC (I/O table, new Q17), guide
  `docs/bench/servo_tester.md` rewritten. All five envs build, no warnings.

**Rationale:** the tester made the CAM spin when "moving" it; position
marks make no sense for a continuous servo.

**Follow-ups:**
- **[OPEN] Q17**: how the firmware knows the cam is open/closed
  (Feedback 360° model? end switches / hall sensor? timed run against
  stops? positional servo instead?). Check if the servo has a yellow 4th wire.
- Measure the cam stop pulse, real direction and turn per 1 s run.
- Confirm the exact Parallax model number.

---

## 2026-12-20 — Cam servo now positional; servo tester for two positional servos

**Summary:**
- Owner found a **Parallax Standard (positional) servo** for the cam and
  confirmed the pawl servo is positional too. This replaces the
  continuous-rotation Parallax and closes Q17 (option d: positional servo).
- `config.h`: `ServoCrCal` / `SERVO_CAM_CR` removed; new
  `SERVO_CAM_CAL = {750, 2250, 1000, 2000}` (Parallax #900-00005 datasheet
  0.75–2.25 ms ≈ 0–180°) [ASSUMED model and values]. `pins.h` comment
  updated.
- `bench_servos` (`servo_tester.cpp`) rewritten: both servos handled the
  same way (positional). Same keys as before (TAB, SPACE, arrows, step,
  number + Enter, c, n/m, ,/., g, x, r) plus **j** = jump to the other mark
  at full speed (checks fast motion / supply sag / reaction time). Panel
  shows the `config.h` limits (`:`) and marks on the bar, the travel between
  the marks in µs and nominal degrees, and `ServoCal` lines for both servos.
  Continuous-rotation code (speed %, stop point, timed run) removed.
- Old `bench_servo_cam` uses `SERVO_CAM_CAL`.
- Docs updated: `docs/bench/servo_tester.md` (rewritten), overview rev. 10,
  `FIRMWARE_LOGIC.md` (I/O table, Q17 decided), pinout, firmware README,
  bench wiring guide. All five envs build, no warnings.

**Rationale:** with two positional servos the useful test is finding the
end positions, the travel and the speed of each servo, not a stop pulse.

**Follow-ups:**
- Confirm the cam servo model (#900-00005?) and that the pawl servo is still
  the DF9GMS.
- Run `bench_servos` on hardware; record both servos' end points in
  `config.h` and the overview; measure the real angle vs. the nominal one.
- Estimate the cam's full-travel time with `j` (input to the fall reaction
  time budget, Q4).
- Still open: whether an end switch on the cam is needed to confirm closure.

---

## 2026-12-20 — Servo tester validated; SparkFun TB6612FNG; new motor tester

**Summary:**
- Owner ran `bench_servos` on hardware with both positional servos: works
  well. Observation: at the MIN end the servos reach their physical limit,
  at the MAX end they do not (tester range caps at 2500 µs). Not changed
  yet: widening `SERVO_US_ABS_MAX` needs the owner's decision.
- Motor driver board confirmed: **SparkFun TB6612FNG** breakout (same chip,
  same pins and `lib/Motor`; outputs printed A01/A02, filter capacitors on
  board).
- New single-key motor tester `firmware/src/bench/motor_tester.cpp`
  (env `bench_motor`, `monitor_echo = no`), replacing the line-command
  `motor_encoder.cpp` (deleted). Arrows = signed duty (crossing zero stops
  at 0), step 1/5/10 %, SPACE run/stop, g = 2 s timed run, x/Enter coast,
  b brake, 0 duty 0, z zero encoder, i invert direction. Panel: state, duty
  bar, encoder count, counts/s, peak, output rpm (once counts/rev is set),
  quadrature errors, counts of the last run.
- New bench protection: a run stops when the encoder sees no motion for
  `BENCH_MOTOR_STALL_MS` = 500 ms at ≥ `BENCH_MOTOR_STALL_MIN_DUTY_PCT` =
  20 % (`config.h`, [ASSUMED], bench only), because the driver has no
  current sensing. Existing limits kept (duty ≤ 60 %, run ≤ 10 s).
- New guide `docs/bench/motor_tester.md`: how the H-bridge, PWM,
  direction, coast/brake, STBY, supplies, current limits and encoder work,
  tester keys, test procedure (start duty, direction, counts per output
  revolution, speed vs duty, optional current measurement).
- Updated: `platformio.ini`, `config.h`, bench wiring guide, firmware
  README, overview rev. 11. All five envs build, no warnings.

**Rationale:** owner preferred the single-key style of the servo tester;
the motor test is next on the bench.

**Follow-ups:**
- Owner to confirm the bench stall-stop values (500 ms, 20 %).
- Decide whether to widen the servo tester's upper bound (now 2500 µs) to
  find the MAX physical limit.
- Run `bench_motor`; record start duty, counts per output revolution
  (`ENC_COUNTS_PER_OUTPUT_REV`), speed vs duty and running current.

---

## 2026-12-21 — Motor tester measures rpm; servo tester bound 2600 µs

**Summary:**
- Owner ran `bench_motor` on hardware: it works. Asked for real rpm and why
  the encoder count grows so fast (answer: the encoder is on the motor
  shaft before the gearbox; counts per output turn = pulses per motor turn
  × 4 × gear ratio).
- `motor_tester.cpp`: new key **k** — after `z` and N hand turns of the
  output shaft, type N then `k` → counts per output rev measured on the
  bench (runtime value; panel shows the `config.h` line to copy). `0` alone
  still sets duty 0; other digits are the number of turns. Panel now shows
  output turns, speed now (0.1 s), 1 s average and peak in counts/s and
  output rpm, and the last run's turns and average rpm.
- Owner widened `SERVO_US_ABS_MAX` from 2500 to 2600 µs in `config.h`
  (servos did not reach their MAX physical end). Recorded in the overview
  and the servo guide.
- Docs: `docs/bench/motor_tester.md` (why counts are high, counts → rpm,
  procedure with k and a visual cross-check), overview rev. 12. All five
  envs build, no warnings.

**Follow-ups:**
- Measure counts per output rev (5 turns, `5 k`, repeat), cross-check by
  eye/video, put the value in `config.h` `ENC_COUNTS_PER_OUTPUT_REV`.
- Speed vs duty curve (1 s avg rpm at 20–60 %).
- Still to confirm: bench stall-stop values (500 ms, 20 %).

---

## 2026-12-21 — Encoder 923 counts/output rev; motor rpm + gear ratio; screen freeze fixed

**Summary:**
- Owner measured counts per output revolution by hand with `k`: 920 and
  925 → `ENC_COUNTS_PER_OUTPUT_REV = 923` in `config.h` [MEASURED].
- New `ENC_COUNTS_PER_MOTOR_REV` (= 4 × encoder PPR) [OPEN, 0].
  `bench_motor` now shows OUTPUT and MOTOR rpm (now / 1 s avg / peak / run
  average), output and motor turns, and the gear ratio = counts per output
  turn / counts per motor turn. New keys: `N m` (z, turn the encoder magnet
  disc N turns, m) and `N e` (encoder PPR from the label). Note: with a
  single encoder on the motor shaft, the gear ratio cannot come from a
  speed comparison, only from the two calibrations. If the encoder is
  11 PPR, the ratio is ≈ 1:21 (not confirmed).
- **Screen freeze fix:** the testers re-sent the full panel (~1.5 kB) up
  to 10–25 times per second; at 115200 baud (~11 kB/s) the link was
  saturated, the loop blocked in Serial writes and the terminal fell
  behind. New `src/bench/ansi_screen.h`: re-sends only the changed lines,
  4 kB TX buffer, all lines re-sent every 3 s to repair the terminal.
  Motor panel updates 4×/s (immediately after a key). Used by
  `bench_servos` and `bench_motor`.
- Servo MAX stuck at 2500 µs: checked — the tester uses
  `SERVO_US_ABS_MAX` (2600) everywhere, no other cap in the code. Likely
  either the board still had the old build, or the servo's own electronics
  stop responding above ≈ 2500 µs. Troubleshooting row added to the servo
  guide.
- Docs: motor and servo guides, overview rev. 13. All five envs build, no
  warnings.

**Follow-ups:**
- Encoder PPR (label) and/or `5 m` → `ENC_COUNTS_PER_MOTOR_REV`, gear ratio.
- Owner to check on the servo panel whether 2600 µs is shown when the servo
  stops moving.
- Speed vs duty curve; stall-stop values (500 ms, 20 %) still to confirm.

---

## 2026-12-21 — Main program v0.1: structure, state machine, cam PID (simulated tension)

**Summary:**
- Owner asked to start the definitive program, very simple first. Owner's
  decisions (asked): resume after a fall → CLIMB; LOWER exactly as
  described (pawl engaged, cam closed, motor off, then cam PID) even though
  the ratchet blocks pay-out; simulated tension = keys + slow drift/noise;
  cam control = PID with gains changeable at run time.
- **Structure** (`firmware/README.md`): `lib/Logic` decides (Controller
  state machine), `src/app` acts (Hardware: servos, motor, encoder),
  `src/console` talks (keys, panel, CSV graph mode). New pure-C++ libraries
  (no Arduino, host-testable): `lib/Logic`, `lib/Pid` (anti-windup,
  derivative on measurement with filter, Ki change without bump),
  `lib/TensionSim` (in LOWER the tension drops as the cam opens, lag 0.3 s,
  noise, drift). `ansi_screen.h` moved to `lib/AnsiScreen` (shared by the
  bench testers and the console).
- **Modes:** IDLE (start, STOP) · CLIMB (pawl lifted, cam open, motor free;
  46 counts of pay-out → FEED) · FEED (5 output turns at 30 %; stall
  500 ms / wrong direction / 8 s timeout → FAULT) · LOWER (pawl engaged,
  cam closed, motor off; after 300 ms cam = PID output × 0.25 of travel) ·
  FALL (all closed, motor off; only RESUME → CLIMB) · FAULT (only STOP).
- `main.cpp`: 50 Hz control loop. `config.h`: new main-program section —
  servo positions `PAWL_US_*`, `CAM_US_*` (**placeholders**),
  `MOTOR_INVERTED`, feed, LOWER and PID values, `SIM_*`; all [ASSUMED].
  `platformio.ini`: `monitor_echo = no` for `sentinel`.
- Logic checked on the PC (MinGW g++, scratch harness, not in the repo):
  feed of exactly 5 turns, fall/resume rules, PID 700 N → 300 N in ≈ 4 s
  without overshoot, load below setpoint → cam closed, stall → FAULT.
- New guide `docs/MAIN_PROGRAM.md` (modes, keys, screen, walk-through,
  simulation, PID tuning procedure, graph mode / logging, settings,
  structure, limitations, troubleshooting). Overview rev. 14,
  `FIRMWARE_LOGIC.md` §4.11. All five envs build, no warnings.

**Follow-ups:**
- Measure servo positions on the mechanism → `PAWL_US_*`, `CAM_US_*`.
- Check `MOTOR_INVERTED` (+ duty must make the count go up).
- Confirm the [ASSUMED] values (feed trigger 46 counts, 30 % duty, 8 s
  timeout, 500 ms stall, LOWER max opening 0.25, setpoint 300 N).
- Later: LOWER per §4.6 (un-load, lift pawl), real load cell, buttons/LEDs,
  unit tests in `test/` (`pio test -e native`), watchdog.

---

## 2026-12-24 — bench_system (servos + motor together), battery monitor, power protection

**Summary:**
- Owner asked for a test that moves both servos and the motor at the same
  time (is the hardware/power capable?), advice on fuses / relay /
  capacitors (today only the hardware and the 10 k STBY pull-down are
  fitted), and battery voltage → percentage code plus how to build the
  sensor.
- **New env `bench_system`** (`src/bench/system_tester.cpp`): reuses
  `src/app/Hardware` (servos only between the `config.h` positions).
  Keys: `q` cam, `w` pawl, `j` both, `c` servo cycling (period `[ ]`,
  200–3000 ms), arrows duty ±5 %, SPACE motor run, `s` STRESS (motor +
  cycling, 10 s), `x` stop all, `N v` battery calibration. Shows battery
  V / % / min / max and the sag of the last run, last reset reason and a
  brown-out counter kept in RTC memory (survives the reset), encoder rpm,
  max loop time. Same bench limits as `bench_motor` (60 %, 10 s, stall
  500 ms at ≥ 20 %).
- **New `lib/Battery`** (pure C++, checked on the PC: 12.8 V → 100 %,
  12.3 V → 63 %, 14.4 V → 2.53 V at the pin): V_bat = V_pin × 57/10 ×
  `BATT_CAL_GAIN`, 1 s low-pass, min/max, gain from a multimeter value,
  % by interpolation in `BATT_SOC_TABLE` (typical resting voltage
  of 12 V lead-acid, from `bench_wiring.md` §5.1). `Hardware` reads
  GPIO 35 (11 dB, 16 × `analogReadMilliVolts`); the main program updates
  it at 10 Hz and shows it on the panel. Display only: low/critical
  thresholds and behaviour stay [OPEN] (`FIRMWARE_LOGIC.md` §4.8).
- `config.h`: battery section (divider, gain, filter, table). `pins.h`:
  `BATTERY_ADC` moved out of "planned".
- Docs: new `docs/bench/system_tester.md`; `bench_wiring.md` §6 (how to
  build the divider, check the joint < 3.3 V before connecting) and §7
  (protection proposal [ASSUMED]: F1 3 A main + switch, F2 2 A motor,
  F3 2 A buck; C1 1000 µF servos, C2 100 µF VM, C3 470 µF buck in, 100 nF
  ADC; relay not needed on the bench, as a second motor cut-off [OPEN];
  polarised battery connector). `pinout.md`, README, overview rev. 15.
  CLAUDE.md / .cursorrules build command now includes `bench_system`.
- All six envs build, no warnings.

**Follow-ups:**
- Owner: build the divider, calibrate `BATT_CAL_GAIN`, run the stress
  test and note battery before/lowest and any brown-out.
- Confirm the fuse/capacitor values; measure the motor stall current
  (lab supply) to confirm F2.
- Decide: relay as a second motor cut-off; second buck for the servos if
  brown-outs appear.
- Decide low/critical battery thresholds and behaviour (§4.8).

---

## 2026-12-27 — Thesis restructured; bibliography fixed; System Design first draft

**Summary:**
- Owner asked for a general review of the thesis and the CAD notes, then
  approved a new structure: the final design in one chapter and the
  process that led to it in another. Template kept: `ntnuthesis` (no MTP
  specific template found; to confirm with the supervisor).
- New chapter order and files (`thesis/Master Thesis/chapters/`):
  `01_introduction`, `02_background` (new; automated belay systems TODO
  and the standards section moved from the testing chapter),
  `03_requirements` (renamed, TODO list of updates), `04_system_design`
  (renamed from technical design), `05_development_process`,
  `06_implementation` (absorbs the former Deployment chapter),
  `07_testing_and_results` (renamed), `08_discussion`, `09_conclusion`.
  Labels kept, so existing cross-references still work.
- `04_system_design`: brief first draft (system overview, mechanical design
  per subsystem, the existing actuator sizing, electronics, control logic
  and firmware architecture), with TODO comments for each section. Added
  a pending-work item: the 20° cam stroke must become ≈ 67°.
- Moved to `05_development_process`: the Phase 1 conceptual sketches, the
  note that the first CAD cam had β ≈ 59°, and the "Report Tools" section
  from the introduction (now also mentions Claude Code and GitHub).
  Subsections for CAD v1, first prototype, redesign, electronics and
  firmware process with TODO notes sourced from the CAD notes and docs/.
- `06_implementation`: subsections for manufacturing, components,
  assembly, electrical integration, firmware (toolchain, structure,
  drivers, control logic, bench programs) and commissioning/calibration.
- Bibliography: added `eu_ppe_2016`, `en15151_1`, `uiaa129` (edition/year
  to verify); removed the non-existent `TFM_Sentinel_2026` citations
  (TODO: source for the 4–8 kN fall-force range and verification of all
  standard thresholds). Introduction "Report Structure" updated.
- Removed unused / duplicate files: chapters `calculs_sentinel.tex`,
  `cam_calculous.tex`, `cam_calculus.tex` (still in git history) and
  `MasterThesis_PolMasFillat.bcf-SAVE-ERROR`.
- Light check only: one `pdflatex -draftmode` pass and `biber` in a
  scratch folder: no errors, 11 citation keys found; only the normal
  first-pass undefined-reference warnings.

**Follow-ups:**
- CAD renders/figures from SolidWorks for chapters 4 and 5.
- Write chapter 5 (iterations) from the CAD notes, then fill chapter 4.
- Update the requirements chapter (wired buttons, lead climbing, battery
  on the ground, manual lever) and the introduction's contributions.
- Survey of automated belay systems (chapter 2).

---

## 2026-12-27 — Agent may commit and push; thesis PDF rebuilt

**Summary:**
- Owner changed the git rule: the agent now commits and pushes to GitHub
  after every significant change (explicit paths only, no personal notes
  or editor state, no history rewriting). `CLAUDE.md` and `.cursorrules`
  §5 updated together.
- Thesis PDF rebuilt with the new structure (pdflatex → biber → pdflatex
  ×2): 46 pages, no errors, no undefined references or citations.
- First commit under the new rule includes the 2026-12-24 firmware work
  (`bench_system`, battery monitor) and the thesis restructuring.

---

## 2026-12-27 — Hardware connection tables in the root README

**Summary:**
- Owner asked for a pinout section in the general README to know at any
  time how to connect the hardware. New `README.md` section "Hardware
  connections (pinout)": summary by GPIO, and per-part tables for the
  TB6612FNG, the motor encoder, both servos, the battery divider, the
  HX711 (planned) and the power distribution with fuses. Source of truth
  stays `firmware/include/pins.h`; `docs/hardware/pinout.md` now asks to
  keep the README tables in sync too.
- Firmware quick start in the README updated (main program and
  `bench_system` instead of the old `bench_servo_cam`).
- Documentation only: no firmware or overview change.

---

## 2026-12-29 — Battery reading calibrated on hardware

**Summary:**
- The board ran `bench_system` with the 47 k / 10 k divider fitted on
  GPIO 35. Uncalibrated reading: 13.41 V (≈ 100 %, table clamps above
  12.7 V); multimeter: **12.39 V**. Calibration sent over serial
  (`12.39 v`) gave gain **0.9233**; the reading then converged to
  ≈ 12.4 V ≈ 74 % (resting-voltage table). `config.h`:
  `BATT_CAL_GAIN = 0.9233f` [MEASURED]. No brown-out seen, battery stable
  13.34–13.48 V (uncalibrated) at idle.
- The uncalibrated error (≈ 8 %) is larger than typical ADC error: worth
  checking the resistor values with the multimeter at some point.
- All six envs build.

**Follow-ups:**
- Upload the new build so the gain survives a reset.
- Run the stress test and note the battery sag.
