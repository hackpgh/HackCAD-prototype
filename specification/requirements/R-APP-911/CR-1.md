---
id: R-APP-911.CR-1
target: R-APP-911
kind: correction
version: pending
date: 2026-12-22
issue: "#141"
summary: "as built (#141): lighter meshes while the camera moves, HackCAD --measure-startup and --measure-orbit, and the benchmark names of the floor run"
from: 055d240ef72f
to: b53115894b79
---

## Clauses

@ C3 edit
~ A-EVAL-1 and A-SOLV-1 MUST keep [-`sketch_solve_200`,-]{+`sketch_drag_200`,+} [-`preview_extrude`-]{+`preview_extrude_200`+} and `rebuild_50` within 16 ms, 100 ms and 1000 ms on the hardware floor

## Files

```diff
--- a/TC-1.md
+++ b/TC-1.md
@@ -6,4 +6,4 @@
 
-**Given** a built app on a CI machine (Qt Test).
+**Given** a built app on a CI machine (Qt Test `measure_test`).
 **When** it is started with `--measure-startup`.
-**Then** it exits with 0 and prints JSON with `window_shown`, `core_ready` and `first_frame`, each greater than 0, with `first_frame` not before the other two.
+**Then** it exits with 0 and prints JSON with `process_start` (0: the other times are milliseconds since the process started), `window_shown`, `core_ready` and `first_frame`, each greater than 0, with `first_frame` not before the other two.
--- a/TC-M1.md
+++ b/TC-M1.md
@@ -6,4 +6,4 @@
 
-**Given** a shop PC with 8 GB of memory and integrated graphics, restarted and left idle for two minutes, with the release build installed.
-**When** `HackCAD --measure-startup` runs five times and `hackcad_bench` once.
-**Then** the median `first_frame` is under 3000 ms, and the three benchmark medians are within 16, 100 and 1000 ms.
+**Given** a shop PC with 8 GB of memory and integrated graphics, restarted and left idle for two minutes, with the release build installed, and an optimised build of the tests.
+**When** `HackCAD --measure-startup` runs five times, and the benchmark programs `sketch_benchmark`, `preview_benchmark` and `rebuild_benchmark` of the test build once each.
+**Then** the median `first_frame` is under 3000 ms, and the medians of `sketch_drag_200`, `preview_extrude_200` and `rebuild_50` are within 16, 100 and 1000 ms.
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,2 @@
-**Requirement.** On the hardware floor, a PC with 8 GB of memory and an integrated graphics chip such as a typical five-year-old lab machine, HackCAD shows an empty document that answers to the mouse in under 3 seconds. The time runs from starting the program to the first drawn frame of the empty Model workspace, and it is the median of five starts after the computer has been restarted and has settled. The app can measure itself: `HackCAD --measure-startup` opens an empty document, prints the time of each phase and closes. The three speed budgets that CI watches must also hold on this machine.
+**Requirement.** On the hardware floor, a PC with 8 GB of memory and an integrated graphics chip such as a typical five-year-old lab machine, HackCAD shows an empty document that answers to the mouse in under 3 seconds. The time runs from starting the program to the first drawn frame of the empty Model workspace, and it is the median of five starts after the computer has been restarted and has settled. The app can measure itself: `HackCAD --measure-startup` opens an empty document of the first type on the start screen (woodworking), prints the time of each phase since the process started and closes; it uses a settings file and a recovery folder of its own, so that it never touches the member's. The three speed budgets that CI watches must also hold on this machine.
 
```
