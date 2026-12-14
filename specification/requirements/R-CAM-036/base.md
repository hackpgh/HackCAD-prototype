---
id: R-CAM-036
title: "Board sequence: drilling, flip and outline"
status: active
version: 0.2.0
rev: 0
page: REQ.CAM
slot: reqs
order: 36
source: [F-CAM-8.AC1, F-CAM-8.AC2, F-CAM-8.C3, F-CAM-8.C4]
constrained_by: [A-CAM-1]
design: [SCR-CAM-05.E2]
requires: [R-CAM-035, R-CAM-017, R-CAM-011]
hash: 4809c9d8a961
---

C1: A-CAM-1 MUST order a single-sided board as isolation, one drilling operation per hole size from the smallest up, and the outline with tabs.
C2: A-CAM-1 MUST order a double-sided board as pin holes and top isolation in setup A, and bottom isolation, drilling and the outline in setup B, flipped on X by default.
C3: A-CAM-1 MUST turn the bottom copper over to match the flip, so that the pads of both sides are concentric with their holes within 0.05 mm.
C4: A-CAM-1 MUST drill with an owned drill within 0.05 mm of the hole's size, or mark the operation "needs a bit" and name the nearest one.
C5: A-CAM-1 MUST cut the outline with a bit of at most 2 mm by default, with four tabs of 2 x 0.5 mm.
C6: A-CAM-1 MUST keep the outline cut 0.2 mm or more away from copper, reporting where that is not possible.
C7: A-CAM-1 MUST drill 0.5 mm into the spoilboard and no deeper.
V1: The night light's job lists four operations, with 12 holes of 0.9 mm and 30 of 1.0 mm.
<!-- file: TC-1.md -->
---
id: TC-1
title: Night light
verifies: [C1, C4, C7]
---

**Runner.** GoogleTest (core)

**Given** the night-light board, with 0.9 and 1.0 mm drills and a 1/16 in end mill owned, in 1.6 mm stock.

**When** the job is made.

**Then** there are four operations: isolation, 12 holes of 0.9 mm, 30 of 1.0 mm, and the outline; the holes end at -2.1 mm.
<!-- file: TC-2.md -->
---
id: TC-2
title: Double-sided
verifies: [C2, C3]
---

**Runner.** GoogleTest (core)

**Given** a board with a pad on both sides at (10, 8) in a blank 40 mm deep in Y.

**When** the job is made.

**Then** setup A holds the pins and top isolation, setup B the rest, and the bottom pad is concentric with the hole within 0.05 mm.
<!-- file: TC-3.md -->
---
id: TC-3
title: Missing drill and tight edge
verifies: [C4, C5, C6]
---

**Runner.** GoogleTest (core)

**Given** a board with a 1.3 mm hole, no drill nearer than 1.5 mm, and a trace 0.1 mm from the edge.

**When** the job is made.

**Then** the drilling operation "needs a bit" and names 1.5 mm, and the outline reports the trace and the 0.1 mm.
<!-- file: TC-M1.md -->
---
id: TC-M1
title: A milled double-sided board
verifies: [C1, C2, C3]
---

**Runner.** manual, on the machine

**Given** a Ready profile, copper-clad, two pins and a confirmed dry run.

**When** the test board is milled on the Genmitsu and checked with a multimeter.

**Then** the holes are within both pads, there is no short between nets, and the board stayed fixed until the last cut.
<!-- file: prose.md -->
**Requirement.** The board is held by its blank until the last cut. Copper is isolated first, then holes are drilled from small to large, and the outline comes last.

- The toolpath engine must order a single-sided board as isolation, one drilling operation per hole size from the smallest up, and the outline with tabs.
- The toolpath engine must order a double-sided board as pin holes and top isolation in setup A, and bottom isolation, drilling and the outline in setup B, flipped on X by default.
- The toolpath engine must turn the bottom copper over to match the flip, so that the pads of both sides are concentric with their holes within 0.05 mm.
- The toolpath engine must drill with an owned drill within 0.05 mm of the hole's size, or mark the operation "needs a bit" and name the nearest one.
- The toolpath engine must cut the outline with a bit of at most 2 mm by default, with four tabs of 2 x 0.5 mm, and must keep the outline cut 0.2 mm or more away from copper, reporting where that is not possible.
- The toolpath engine must drill 0.5 mm into the spoilboard and no deeper.

**Rationale.** "Drilling comes before the outline, so the board stays held down until the last cut" (SRC-21#p14). The hole counts are from SRC-21#p13. The order of the double-sided board follows SRC-16#p26. The sizes of the tabs and distances are assumed.

**Verification.** GoogleTest with the night light and the double-sided handheld board. The board milled at the space is the stage gate. The night light's job lists four operations, with 12 holes of 0.9 mm and 30 of 1.0 mm.
