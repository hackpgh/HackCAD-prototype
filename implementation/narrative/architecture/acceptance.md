---
title: Tutorial steps as tests
---

# Tutorial steps as tests

How the steps of the tutorials run as tests in the real window, and how each step's picture is compared with the picture of
an earlier build. It realizes part of A-TEST-1 and implements R-APP-906 and R-APP-907. Results are read with `hc_query`
(R-APP-916).

The app is compared with itself, never with the tutorial pictures or the mockups: those are drawings. Whether a screen has
the parts its design names is checked by [Screens and mockups](screens.md), which stays as it is.

## One step

```mermaid
flowchart TD
  ctest["ctest case acceptance.S7.01"] --> run["runStep()"]
  run --> fresh["New project, empty settings,<br/>the window at the start screen"]
  fresh --> reach{"An earlier step?"}
  reach -->|"its saved project exists"| open["open it from the start screen"]
  reach -->|"no saved project"| replay["replay the earlier steps"]
  reach -->|"step 1"| script
  open --> script["The script: clicks, typing and choices<br/>on named controls, through the Driver"]
  replay --> script
  script -->|"Driver::expect"| query["Project::query → hc_query<br/><small>read only</small>"]
  script --> picture["Picture of the window, 1440 × 900<br/><small>3D view included</small>"]
  picture --> compare{"Accepted picture of this system?"}
  compare -->|none| notaccepted["not accepted: passes"]
  compare -->|"taken another way"| notcomparable["not comparable: passes"]
  compare -->|"yes"| verdict{"Within the tolerance?"}
  verdict -->|yes| same["same: passes"]
  verdict -->|no| differs["differs: fails, keeps three pictures"]
```

| File | What it does |
|---|---|
| `tests/acceptance/harness/driver.h` | `Driver`: what a script may do. `click`, `type`, `press`, `choose` and the checks `expectShown`, `expectChoices`, `expect`, `waitForRebuild` |
| `tests/acceptance/harness/steps.h` | `Tutorial`, `Step` and `runStep()`: starting a step, its picture, its comparison and its report |
| `tests/acceptance/harness/pictures.h` | Taking a picture, the tolerance, `compare()`, and the setup a picture was taken with |
| `tests/acceptance/tutorials/` | One file per tutorial with its scripts; `tutorials.cpp` lists them |
| `tests/acceptance/CMakeLists.txt` | One ctest case per step, `acceptance.<tutorial>.<nn>`, labelled `acceptance`. A new step goes into `acceptance_steps` here |
| `tests/acceptance/acceptance_test.cpp` | The program the cases run: `acceptance_test step:S7.01` |
| `tests/acceptance/harness_test.cpp` | Tests of the harness itself: tolerance, the 3D view in the picture, a moved button, a broken and a stuck step, a later step alone |
| `tests/acceptance/baselines/<os>/` | The accepted pictures, each with the setup it was taken with |
| `tools/baselines.py` | `accept` copies pictures into the baselines; `report` lists a run's steps on the page of a CI run |
| `tests/buildsystem/test_baselines.py`, `test_acceptance_scripts.py` | The accept command, and that scripts use nothing but the Driver |

## What a script can do

A script is a function that gets a `Driver` and nothing else. It names controls by their object name, as the screens give them
(`SCR-SHELL-01.E5`, `type-print3d`, `units-in_decimals`), and the Driver sends real mouse and key events to them with Qt Test.
A control that is missing, hidden or disabled fails the step, as it would stop a member.

The Driver holds the project as `const Project &`, and the only thing it calls on it is `Project::query()`, which calls
`hc_query`. `hc_query` cannot change the document. So a script cannot change the model except through the window, and a check
reads the same views that the core gives every other reader. `test_acceptance_scripts.py` keeps it that way: a script includes
only `driver.h` and `tutorials.h` and uses no `hc_` function, no `Project`, no `findChild` and no event other than the Driver's.

Waiting for a rebuild counts the `Project::rebuilt` signals since the last action, so no delay is fixed. The wait ends after
30 s (`Driver::defaultLimit`); slow runners on GitHub stay far below it.

A failed check reads `S7 step 1: SCR-SHELL-01.E5 — expected Model workspace, actual Start screen`: the tutorial, the step, the
control or value checked, and both values. The first failure of a step is the one reported.

## Where a later step starts

Each step saves its project to `build/<preset>/acceptance/<step>/<name>.hackcad` when its checks pass. The next step opens that
file through the start screen's list of recent projects, as a member would. If it is not there (the step before it was not
run, or failed), the earlier steps are replayed first. ctest runs `Sample.02` after `Sample.01` when both are chosen.

## The picture

The window is 1440 × 900 pixels at scale 1, in the light theme, with menu and tooltip animations off and a text cursor that
does not blink. Tests run with Qt's `offscreen` platform, where the 3D view hands the renderer's picture to the window, so a grab
of the window includes it. The picture is taken once the camera is still and two grabs in a row are equal.

### What counts as a difference

A pixel differs when one of its colour channels differs by more than 8 of 255. A step fails when

- more than 0.1% of the pixels differ (1,296 of 1,296,000), or
- more than 64 pixels differ in one 32 × 32 square (squares are counted every 16 pixels), or
- the sizes differ.

The square rule came from proving the test: a toolbar button moved by 10 pixels changed 197 pixels, 0.015% of the window, which
the 0.1% rule alone let pass. A flat button's text is small in a large window. In the square around it, 197 pixels differ.

Small differences that are harmless stay under both rules: the same build gave the same picture in every run, and changes of
up to 8 in each channel pass.

### Taken another way: not comparable

Each picture is taken with a setup: the system, the Qt version, what drew the 3D view (the name of the graphics device, or `llvmpipe … (processor)`
on Linux and WARP on Windows), and the font. The accepted picture keeps its setup beside it in `<step>.json`. When the run's
setup is different, the step is listed as `not comparable` and passes. A new Qt, a driver update on GitHub's computers or another
default font changes many pixels, and none of them is a fault of HackCAD; the pictures are accepted again instead.

This is also why the pictures are kept per system and come from CI: Linux and Windows draw with the processor, and their fonts
are wider than the Mac's.

## Where the earlier pictures come from

The accepted pictures are kept in the repository, in `tests/acceptance/baselines/<os>/`. Making them from the previous commit in
the same run was rejected: it doubles the build, which on GitHub takes minutes, and a difference would then only say that this
commit changed something, not that the screen left what a person had accepted.

None are accepted yet. Until they are, every step passes and is listed as `not accepted` on the page of each run.

## Accepting a change of a screen

1. CI offers the folder of each system as the download `acceptance-<preset>`, and the page of the run lists every step with its
   verdict. A step that differs has `<step>.new.png`, `<step>.baseline.png` and `<step>.diff.png`, in which the differing pixels
   are red on a faded copy of the baseline.
2. Look at the pictures. If the change is meant, accept it:
   `python3 tools/baselines.py accept S7.01 --os linux --from <downloaded folder>` (or `all` for every step of the folder).
3. Commit the new baselines with the change that caused them, so the review shows both.

The command refuses a step whose checks failed and a picture of another system, and accepts nothing when one of the steps asked
for is refused. A Mac user accepts the Windows pictures this way. Nothing accepts pictures automatically.

## Time in CI

Each step takes about 0.3 s on a Mac, and the harness test about 2 s. On GitHub, where Linux and Windows draw with the
processor, a step is expected to take a few seconds, so the five steps and the harness test add well under a minute to each
build job. No second build is needed. The download is about 100 KB per picture.

## Steps that exist

| Case | Tutorial step | Started from |
|---|---|---|
| `acceptance.S2.01` | S2 step 1: a 3D print project `cam-slider` with Motion and Electronics | the start screen |
| `acceptance.S7.01` | S7 step 1: a 3D print project `bit-bins` | the start screen |
| `acceptance.S8.01` | S8 step 1: a 3D print project `flying-toaster` with Motion and Electronics | the start screen |
| `acceptance.Sample.01`, `Sample.02` | A two-step sample: create, then change the units to decimal inches | the saved step 1, or a replay |

Only step 1 of the tutorials is scripted. The later steps are added as they are scripted.

## Known gaps

- The pictures of Linux and Windows have not yet been accepted, so the visual comparison guards nothing in CI until someone
  accepts the first ones.
- The steps have run on macOS; their first run on Linux and Windows is GitHub's.
- `Driver` has no drag yet; no step needs one.

## Revision history

| Version | Date | Change |
|---|---|---|
| 1 | 2026-12-30 | Why the later steps are missing (audit, #402) |
