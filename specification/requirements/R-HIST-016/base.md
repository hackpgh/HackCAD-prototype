---
id: R-HIST-016
title: Show the finished part while its sketch is edited
status: active
version: 0.2.0
rev: 0
page: REQ.HIST
slot: reqs
order: 16
requires: [R-HIST-002, R-HIST-014]
source: [F-HIST-5.AC1, F-HIST-5.AC2, F-HIST-5.AC3, F-HIST-5.AC5]
constrained_by: [A-UI-1, A-EVAL-1, A-SOLV-1, A-REND-1]
design: [SCR-MODEL-04.E3, SCR-MODEL-04.E6, SCR-MODEL-04.S3, SCR-MODEL-04.S5, SCR-MODEL-04.I3]
hash: 50e9a02ba0c8
pins: [specification@0.10.1]
---

C1: A-UI-1 MUST show the finished part when a sketch that feeds later steps is opened, and offer the switch Result / At this step, with Result as the default each time.
C2: A-UI-1 MUST show the part as built just before the steps that use the sketch when At this step is chosen, without changing the rollback position.
C3: A-UI-1 MUST request a rebuild 150 ms after the last pointer movement of a drag, and at once when a value is typed or a drag ends.
C4: A-UI-1 MUST draw every solved position of the sketch during a drag without waiting for the rebuild.
C5: A-REND-1 MUST draw the outline of the faces that differ from the part at the opening of the sketch as dashed lines until the sketch is finished.
C6: A-UI-1 MUST keep the last good solid visible while a rebuild runs or a later step fails.
V1: A recorded drag shows the sketch at every frame and one rebuild per pause.
<!-- file: TC-1.md -->
---
id: TC-1
title: Result and At this step
verifies: [C1, C2]
---

Qt Test.

**Given** the toaster body: footprint sketch 90 × 60, Extrude 1, Fillet 2, Shell 1.

**When** the sketch is opened, At this step is chosen, then the sketch is closed and opened again.

**Then** at first the rounded hollow body is visible; At this step shows no body; the second opening shows Result; the rollback position never changes.
<!-- file: TC-2.md -->
---
id: TC-2
title: One rebuild per pause
verifies: [C3, C4]
---

Qt Test.

**Given** the same sketch, with a rebuild that takes 60 ms.

**When** a corner is dragged for 1 s, held still for 400 ms, dragged for 1 s and released; then 100 is typed for the width.

**Then** three rebuilds are published (pause, release, typed value); the first is requested 150 ms (± 30 ms) after the pause begins; no frame of the sketch takes more than 33 ms.
<!-- file: TC-3.md -->
---
id: TC-3
title: Old outline and last good solid
verifies: [C5, C6]
---

Qt Test.

**Given** a 90 × 60 sketch with sharp corners, Extrude 1 of 70 mm and Shell 1 of 2 mm; the sketch is open.

**When** the width is typed as 120, then the depth as 3 mm so that the shell fails; the last value is undone and Finish sketch is clicked.

**Then** after the first value the old 90 mm outline is dashed; after the second the 120 mm solid is still visible and the Shell 1 chip is red; after finishing no dashed line is left.
<!-- file: prose.md -->
**Requirement.** When a sketch is opened that later steps use, the finished part stays on screen. A switch in the banner changes between Result, which is the default each time, and At this step, which shows the part just before the sketch was used. During a drag the sketch follows the pointer at full speed. The solid is rebuilt in the background 150 ms after the pointer stops, and at once when a value is typed or the drag ends. Until the new solid is ready, or if a later step can no longer be built, the last good one stays. The old outline of the faces that changed is drawn dashed until the sketch is finished, so that before and after can be compared.

**Rationale.** Members expect to see what their change does (SRC-28#p7). Separating the sketch from the solid keeps the drag smooth on any part.

**Verification.** A recorded drag in the app, with the number of rebuilds and the frame times.
