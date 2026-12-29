---
id: R-CAM-003
title: Work zero, marker and explanations
status: active
version: 0.2.0
rev: 0
page: REQ.CAM
slot: reqs
order: 3
source: [F-CAM-1.AC2, F-CAM-1.C3]
constrained_by: [A-CAM-1, A-REND-1, A-HELP-1]
design: [DLG-CAM-01.E4, DLG-CAM-01.E5, SCR-CAM-01.E5, DLG-CAM-01.I2, UXR-CAM-002.C1]
requires: [R-CAM-002]
hash: f62a2a5d5c53
pins: [specification@0.20.9]
---

C1: A-CAM-1 MUST let the zero be set to the top or the bottom of the stock at any of nine positions (four corners, four edge middles, the centre), or to a picked point on the stock.
C2: A-CAM-1 MUST default to the top, front-left corner.
C3: A-CAM-1 MUST express every coordinate of a setup relative to that setup's zero, with X to the right, Y to the back and Z up.
C4: A-REND-1 MUST draw the zero on the stock as three labelled axes that stay the same size on screen at any zoom.
C5: A-UI-1 MUST show the one-sentence explanations of Zero and Stock margin on hover and on keyboard focus.
C6: A-CAM-1 MUST mark the job's simulation out of date when the zero changes.
V1: Changing the zero from a corner to the centre moves every coordinate by half of the blank.
<!-- file: TC-1.md -->
---
id: TC-1
title: Coordinates follow the zero
verifies: [C1, C2, C3]
---

**Runner.** GoogleTest (core)

**Given** a 100 x 60 x 20 mm blank with a hole at its exact centre, 20 mm deep from the top.

**When** the zero is top front-left, then top centre, then bottom front-left.

**Then** the hole is at (50, 30) from Z 0 to -20, then at (0, 0) from Z 0 to -20, then at (50, 30) from Z 20 to 0.
<!-- file: TC-2.md -->
---
id: TC-2
title: Moving zero ends the pass
verifies: [C6]
---

**Runner.** GoogleTest (core)

**Given** a job with a clean simulation.

**When** the zero is moved to the centre.

**Then** the simulation is reported out of date.
<!-- file: TC-3.md -->
---
id: TC-3
title: Marker and explanations
verifies: [C4, C5]
---

**Runner.** Qt Test (shell)

**Given** a new job.

**When** the view is zoomed by 4x, and focus is moved by keyboard to Zero and to Stock margin.

**Then** the marker keeps its size within 2 px at the top front-left corner, and each field's one-sentence explanation is shown.
<!-- file: prose.md -->
**Requirement.** Zero is the point on the blank where the member touches off the bit. It is chosen from fixed places on the stock, drawn on the stock at all times, and explained in one sentence.

- The toolpath engine must let the zero be set to the top or the bottom of the stock at any of nine positions (four corners, four edge middles, the centre), or to a picked point on the stock, and must default to the top, front-left corner.
- The toolpath engine must express every coordinate of a setup relative to that setup's zero, with X to the right, Y to the back and Z up.
- The viewport must draw the zero on the stock as three labelled axes that stay the same size on screen at any zoom.
- The app window must show the one-sentence explanations of Zero and Stock margin on hover and on keyboard focus.
- The toolpath engine must mark the job's simulation out of date when the zero changes.

**Rationale.** "Zero" and "stock margin" are new ideas for most woodworkers (SRC-20#p26, UF-26). A wrong zero is also the easiest way to cut in the wrong place.

**Verification.** GoogleTest checks coordinates against hand-worked values. Qt Test checks the marker and the explanations. Changing the zero from a corner to the centre moves every coordinate by half of the blank.
