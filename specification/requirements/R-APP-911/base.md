---
id: R-APP-911
title: Fast start on the slowest supported computer
status: active
version: 0.2.0
rev: 0
page: REQ.APP
slot: reqs
order: 911
source: [A-TEST-1.P5, F-APP-5, SRC-15#p57]
constrained_by: [A-UI-1, A-EVAL-1, A-SOLV-1]
requires: [R-APP-909]
hash: 055d240ef72f
pins: [specification@0.19.16]
---

C1: A-UI-1 MUST show an interactive empty document in under 3.0 s from process start on the hardware floor, as the median of five starts
C2: A-UI-1 MUST, when started with `--measure-startup`, open an empty document, print process start, window shown, core ready and first frame in milliseconds as JSON, and exit with 0
C3: A-EVAL-1 and A-SOLV-1 MUST keep `sketch_solve_200`, `preview_extrude` and `rebuild_50` within 16 ms, 100 ms and 1000 ms on the hardware floor
V1: The release notes of 1.0 hold the measured values of the floor machine, all within budget
<!-- file: TC-1.md -->
---
id: TC-1
title: The app measures its own start
verifies: [C2]
---

**Given** a built app on a CI machine (Qt Test).
**When** it is started with `--measure-startup`.
**Then** it exits with 0 and prints JSON with `window_shown`, `core_ready` and `first_frame`, each greater than 0, with `first_frame` not before the other two.
<!-- file: TC-M1.md -->
---
id: TC-M1
title: Start time on the floor machine
verifies: [C1, C3]
---

**Given** a shop PC with 8 GB of memory and integrated graphics, restarted and left idle for two minutes, with the release build installed.
**When** `HackCAD --measure-startup` runs five times and `hackcad_bench` once.
**Then** the median `first_frame` is under 3000 ms, and the three benchmark medians are within 16, 100 and 1000 ms.
<!-- file: prose.md -->
**Requirement.** On the hardware floor, a PC with 8 GB of memory and an integrated graphics chip such as a typical five-year-old lab machine, HackCAD shows an empty document that answers to the mouse in under 3 seconds. The time runs from starting the program to the first drawn frame of the empty Model workspace, and it is the median of five starts after the computer has been restarted and has settled. The app can measure itself: `HackCAD --measure-startup` opens an empty document, prints the time of each phase and closes. The three speed budgets that CI watches must also hold on this machine.

**Rationale.** Shop PCs are shared and often old; a slow start is the first thing a new member sees (SRC-15#p57). CI machines are faster than the floor, so this must be measured on a real one. The measuring option, the median of five and the wait after restart are assumed.

**Verification.** A tester runs the measurements on the shop's floor machine and keeps the output with the release. An automatic test checks that the option works and reports every phase.
