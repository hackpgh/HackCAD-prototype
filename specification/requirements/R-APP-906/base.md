---
id: R-APP-906
title: Tutorial steps run as scripts in the real window
status: active
version: 0.2.0
rev: 0
page: REQ.APP
slot: reqs
order: 906
source: [A-TEST-1.K1, ADR-7, SRC-29#p1, SRC-29#p7, SRC-25#p2, SRC-27#p2, SRC-24#p2]
constrained_by: [A-TEST-1, A-UI-1]
requires: [R-APP-902]
hash: fcc61e057f0d
---

C1: A-TEST-1 MUST register one ctest case per scripted step named `acceptance.<tutorial>.<nn>` with the label `acceptance`
C2: A-TEST-1 MUST act only by mouse and key events on controls found by object name
C3: A-TEST-1 MUST wait for the event that ends a rebuild instead of a fixed delay
C4: A-TEST-1 MUST run a step that depends on earlier steps on its own, from the saved result of the step before it, or by replaying the earlier steps when there is none
C5: A-TEST-1 MUST report for a failed step the tutorial, the step, the control or value checked, and the expected and actual values
C6: A-TEST-1 MUST include passing scripts for step 1 of S2, S7 and S8 on macOS, Linux and Windows
C7: A-TEST-1 MUST read results only with `hc_query` of A-API-1
C8: A-TEST-1 MUST fail a step after waiting 30 s, naming what it waited for
V1: `ctest --test-dir build -L acceptance` runs `acceptance.S2.01`, `acceptance.S7.01` and `acceptance.S8.01`; removing the Create button's action fails all three
<!-- file: TC-1.md -->
---
id: TC-1
title: Bins step 1 creates a 3D print project
verifies: [C1, C2, C6, C7]
---

**Given** the app at its start screen with empty settings (Qt Test, `acceptance.S7.01`).
**When** the script clicks 3D print, leaves the tool sets off, types `bit-bins` and clicks Create.
**Then** the Model tab is showing with an empty viewport, and the core reports project type `print3d`, name `bit-bins`, units `mm`, no tool sets and no parts.
<!-- file: TC-2.md -->
---
id: TC-2
title: Slider and toaster step 1 turn on tool sets
verifies: [C1, C2, C6, C7]
---

**Given** the app at its start screen (`acceptance.S2.01` and `acceptance.S8.01`).
**When** the scripts click 3D print, turn on Motion and Electronics, type `cam-slider` or `flying-toaster`, and click Create.
**Then** the core reports type `print3d`, the tool sets `motion` and `electronics`, units `mm` and the typed name, and the tool-set switcher shows Model, Motion and Electronics.
<!-- file: TC-3.md -->
---
id: TC-3
title: A stuck or broken step explains itself
verifies: [C3, C5, C8]
---

**Given** a test build in which Create does nothing, and another in which the rebuild-finished event is never sent.
**When** `acceptance.S7.01` runs on the first and a step that waits for a rebuild runs on the second.
**Then** the first fails with `S7 step 1`, the object name of the control, expected `Model workspace` and actual `Start screen`; the second fails after 30 s naming the event it waited for.
<!-- file: TC-4.md -->
---
id: TC-4
title: A later step runs alone
verifies: [C4]
---

**Given** a saved result of a two-step sample tutorial's step 1.
**When** only its step 2 is run with `ctest -R`.
**Then** it opens the saved project, performs step 2 and passes; with the saved result deleted, it replays step 1 first and also passes.
<!-- file: prose.md -->
**Requirement.** Each tutorial step becomes one Qt Test script. It finds controls by their object name, clicks, drags and types as a person would, waits until the model has finished rebuilding, and then checks the result by asking the core. Steps of one tutorial build on each other: the script for step 5 first replays steps 1 to 4, or opens the project those steps saved. Scripts are named after tutorial and step, such as `acceptance.S7.01`, and can be run one by one or all together.

The first scripts cover step 1 of three tutorials: the bins (S7: a 3D print project `bit-bins` with no tool sets), the camera slider (S2: `cam-slider`, 3D print, with Motion and Electronics) and the flying toaster (S8: `flying-toaster`, 3D print, with Motion and Electronics, millimetres).

**Rationale.** The nine tutorials are the acceptance tests of the whole plan (SRC-29#p1). Acting through the window and checking through the core finds both kinds of fault: a button that does nothing, and a model that is wrong. The test names and the 30-second limit are assumed.

**Verification.** The three scripts pass on all three systems. Broken versions of the app make them fail with a message that names the step and the control.
