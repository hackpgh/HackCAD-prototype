---
id: R-FEAT-011
title: Chamfer by distance, two distances or angle
status: active
version: 0.2.0
rev: 0
page: REQ.FEAT
slot: reqs
order: 11
requires: [R-FEAT-010]
source: [F-FEAT-3.AC4]
constrained_by: [A-EVAL-1, A-KERN-1, A-UI-1, M-FEAT-1]
design: [SCR-MODEL-06.E7, SCR-MODEL-06.E8, SCR-MODEL-06.I3]
hash: 7e505142f5f2
pins: [specification@0.12.6]
---

C1: A-EVAL-1 MUST bevel the edges of each group by Equal distance, Two distances, or Distance + angle, with groups, chains and references as in R-FEAT-010.
C2: A-EVAL-1 MUST measure a distance along the face from the edge, and the angle from the face that carries the distance, from more than 0° to less than 90°.
C3: A-EVAL-1 MUST exchange the two faces with Flip side, and keep the same face first along a whole chain.
C4: A-UI-1 MUST keep edges, groups and first values when the member switches between Fillet and Chamfer.
V1: The label tab of the bin is bevelled and its slope measured.
<!-- file: TC-1.md -->
---
id: TC-1
title: Three types
verifies: [C1, C2]
---

GoogleTest.

**Given** a 40 × 30 × 20 mm box and one 40 mm edge.

**When** it is bevelled by 2; by 2 and 4; by 3 at 30°.

**Then** the removed volumes are 80, 160 and 103.923 mm³ (± 0.01).
<!-- file: TC-2.md -->
---
id: TC-2
title: Label tab
verifies: [C1, C2]
---

GoogleTest.

**Given** a wall with a tab 12 mm deep and 1.2 mm thick, joined to a block below it as in the tutorial's bin.

**When** the lower edge is bevelled with 11 mm and 45°.

**Then** the new face makes 45.0° (± 0.01°) with the horizontal.
<!-- file: TC-3.md -->
---
id: TC-3
title: Flip and switch
verifies: [C3, C4]
---

Qt Test.

**Given** a loop of four top edges of a box, bevelled with 2 on the top and 4 on the sides.

**When** Flip side is clicked; then Fillet is chosen and Chamfer again.

**Then** on all four sides the 4 mm are on the top; after switching twice the same edges and values are there.
<!-- file: prose.md -->
**Requirement.** A chamfer bevels edges in the same groups as a fillet. It is set by one equal distance, by two distances, or by a distance and an angle. Distances are measured along the faces from the edge; the angle is measured from the face that carries the distance and lies between 0° and 90°. Flip side exchanges the two faces, and along a chain the same side always comes first. Switching between Fillet and Chamfer keeps the picked edges and groups.

**Rationale.** Distance and angle set a slope that prints without supports directly (SRC-25#p10). A consistent side along a chain avoids a bevel that jumps from face to face.

**Verification.** Section area and slope.
