---
id: R-CAM-015
title: Facing
status: active
version: 0.2.0
rev: 0
page: REQ.CAM
slot: reqs
order: 15
source: [F-CAM-2.C2]
constrained_by: [A-CAM-1]
design: [SCR-CAM-02.E1]
requires: [R-CAM-009]
hash: af6bd9eb147a
pins: [specification@0.21.4]
---

C1: A-CAM-1 MUST cover the whole chosen face with passes that overlap by at least 10% of the tool's diameter and run past its edges by half of the diameter, unless a neighbouring wall or a clamp is in the way.
C2: A-CAM-1 MUST remove exactly the allowance, in the number of passes or the depth per pass that the member chose.
C3: A-CAM-1 MUST keep the tool out of neighbouring walls and report the strip that it could not face.
C4: A-CAM-1 MUST approach the first cut from outside the stock.
V1: The casting's 2 mm allowance is gone after two passes of 1 mm, and no strip is left.
<!-- file: TC-1.md -->
---
id: TC-1
title: The side plate
verifies: [C1, C2, C4]
---

**Runner.** GoogleTest (core)

**Given** a 200 x 120 mm face 2 mm proud and a 12.7 mm tool with 2 passes.

**When** the path is made.

**Then** two layers of 1 mm cover the whole face with at least 1.27 mm of overlap, and the first contact is from outside the stock.
<!-- file: TC-2.md -->
---
id: TC-2
title: Beside a wall
verifies: [C3]
---

**Runner.** GoogleTest (core)

**Given** the same face with a wall 10 mm high along one edge.

**When** the path is made.

**Then** the wall is not touched, and the strip beside it is reported with its width.
<!-- file: prose.md -->
**Requirement.** Facing flattens a blank or removes the allowance from a casting. Passes follow the blank's real shape.

- The toolpath engine must cover the whole chosen face with passes that overlap by at least 10% of the tool's diameter and run past its edges by half of the diameter, unless a neighbouring wall or a clamp is in the way.
- The toolpath engine must remove exactly the allowance, in the number of passes or the depth per pass that the member chose.
- The toolpath engine must keep the tool out of neighbouring walls and report the strip that it could not face.
- The toolpath engine must approach the first cut from outside the stock.

**Rationale.** The casting tutorial faces 2 mm in two passes (SRC-22#p14, SRC-22#p15). Running past the edge avoids a ridge. The overlap is assumed.

**Verification.** GoogleTest with a flat blank and with a face that is beside a wall. The casting's 2 mm allowance is gone after two passes of 1 mm, and no strip is left.
