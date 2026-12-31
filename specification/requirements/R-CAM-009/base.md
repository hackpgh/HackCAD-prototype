---
id: R-CAM-009
title: Operations made from the model's features
status: active
version: 0.2.0
rev: 0
page: REQ.CAM
slot: reqs
order: 9
source: [F-CAM-2.AC1, F-CAM-2.C1]
constrained_by: [A-CAM-1, A-EVAL-1, A-NAME-1]
design: [SCR-CAM-01.E3, SCR-CAM-01.E7, SCR-CAM-02.E2, SCR-CAM-01.I4, SCR-CAM-01.S4]
requires: [R-CAM-001, R-CAM-006]
hash: 4c9adbc7abbe
pins: [specification@0.21.4]
---

C1: A-CAM-1 MUST create one operation for each machining feature that can be reached from the setup's side, taking the shape, the depth and the side from the feature.
C2: A-CAM-1 MUST order new operations as pin holes, facing, pockets, holes, countersinks, engraving and the outline, with the outline always last in the job.
C3: A-CAM-1 MUST refuse a manual order that puts the outline before another operation of the same side, or anything before the pin holes.
C4: A-CAM-1 MUST list the features that can only be reached from the other side.
C5: A-CAM-1 MUST NOT create an operation that cuts through the part to reach them.
C6: A-CAM-1 MUST follow a changed feature.
C7: A-CAM-1 MUST mark an operation as a problem, keeping its settings, when its feature has been deleted.
C8: A-CAM-1 MUST limit the depth to the stock's thickness.
C9: A-CAM-1 MUST end a through cut 0.5 mm below the stock.
C10: A-REND-1 MUST draw cutting moves as solid lines and moves above the stock as dotted lines, with only the selected operation at full strength.
V1: The router table top gives five operations for setup A without any entry by the member.
<!-- file: TC-1.md -->
---
id: TC-1
title: The router table top
verifies: [C1, C2, C4, C5]
---

**Runner.** GoogleTest (core)

**Given** the model with two T-track slots (one pattern), a bit opening, screw holes, countersinks, an engraved scale, and a recess on the underside.

**When** a job is created for the top.

**Then** five operations are made in the order pocket, bit opening, holes, countersink, engrave, and the recess is listed as "reached from the other side".
<!-- file: TC-2.md -->
---
id: TC-2
title: The outline stays last
verifies: [C3]
---

**Runner.** GoogleTest (core)

**Given** a job with pin holes, a pocket and an outline.

**When** the outline is moved above the pocket, and the pocket above the pin holes.

**Then** both moves are refused with the reason, and the order is unchanged.
<!-- file: TC-3.md -->
---
id: TC-3
title: The model changes
verifies: [C6, C7, C8, C9]
---

**Runner.** GoogleTest (core)

**Given** a pocket 9.525 mm deep and a through hole in 19.05 mm stock.

**When** the pocket is made 6 mm deep, and then its feature is deleted.

**Then** the operation's depth becomes 6 mm, and then the operation is marked as a problem with its bit and feeds kept; the through hole ends at Z -19.55 mm.
<!-- file: TC-4.md -->
---
id: TC-4
title: Reading the paths
verifies: [C10]
---

**Runner.** Qt Test (shell)

**Given** a job with a pocket and an engraving.

**When** the engraving is selected.

**Then** its cuts are solid and its moves above the stock dotted, and the pocket's path is faded.
<!-- file: prose.md -->
**Requirement.** Pockets, holes, text and the outline already on the model become operations when the job is created. They stay linked to the model, and run in a safe order.

- The toolpath engine must create one operation for each machining feature that can be reached from the setup's side, taking the shape, the depth and the side from the feature.
- The toolpath engine must order new operations as pin holes, facing, pockets, holes, countersinks, engraving and the outline, with the outline always last in the job.
- The toolpath engine must refuse a manual order that puts the outline before another operation of the same side, or anything before the pin holes.
- The toolpath engine must list the features that can only be reached from the other side, and must not create an operation that cuts through the part to reach them.
- The toolpath engine must follow a changed feature, and must mark an operation as a problem, keeping its settings, when its feature has been deleted.
- The toolpath engine must limit the depth to the stock's thickness, and must end a through cut 0.5 mm below the stock.
- The viewport must draw cutting moves as solid lines and moves above the stock as dotted lines, with only the selected operation at full strength.

**Rationale.** This is the step that "removes the hardest CAM setup work" (SRC-20#p28). An outline cut too early releases the part while it is still being cut. The 0.5 mm overcut is assumed.

**Verification.** GoogleTest uses the router table model and edits it. The router table top gives five operations for setup A without any entry by the member.
