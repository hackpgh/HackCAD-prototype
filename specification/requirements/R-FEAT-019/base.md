---
id: R-FEAT-019
title: Mirror a step or body and keep it linked
status: active
version: 0.2.0
rev: 0
page: REQ.FEAT
slot: reqs
order: 19
requires: [R-HIST-004, R-FEAT-009]
source: [F-FEAT-6.AC3, F-FEAT-6.AC5, F-FEAT-6.C4, F-FEAT-6.C5]
constrained_by: [A-EVAL-1, A-KERN-1, A-UI-1, M-FEAT-1, M-PART-1, A-DOC-1]
design: [SCR-MODEL-11.E8, SCR-MODEL-11.E9, SCR-MODEL-11.E12]
hash: 6d9f52a455be
pins: [specification@0.12.6]
---

C1: A-EVAL-1 MUST mirror picked steps, bodies or a whole part about a plane, a flat face, or the middle plane of a part.
C2: A-EVAL-1 MUST compute a part's middle plane from its current bounding box in the chosen direction, and move the copy when the plane moves.
C3: A-EVAL-1 MUST make an exact mirror image and change nothing else.
C4: A-EVAL-1 MUST rebuild a linked copy after every change of its original; linked MUST be the default.
C5: A-DOC-1 MUST turn the copy into an independent body with its present shape when Keep linked is switched off.
C6: A-UI-1 MUST show the tooltip "Makes a matching copy on the other side" for Mirror.
V1: A motor end is mirrored about a rail, and the rail is lengthened.
<!-- file: TC-1.md -->
---
id: TC-1
title: Motor end and rail
verifies: [C1, C2, C3, C4]
---

GoogleTest.

**Given** an end plate at X 0 on a rail of rail_len = 600 along X, with four holes to one side.

**When** the plate is mirrored about the rail's middle plane; rail_len becomes 800; one hole becomes larger.

**Then** the copy lies at X 600, then at 800, has the same volume as the original (± 1e-6 relative), its holes on the mirrored side, and follows the change of the hole.
<!-- file: TC-2.md -->
---
id: TC-2
title: Not linked any more
verifies: [C5]
---

GoogleTest.

**Given** the mirrored plate of TC-1.

**When** Keep linked is switched off and the original becomes 2 mm thicker; undo is called twice.

**Then** the copy keeps its thickness; after the undo it is linked again.
<!-- file: TC-3.md -->
---
id: TC-3
title: Tooltip
verifies: [C6]
---

Qt Test.

**Given** the Model toolbar.

**When** Mirror is hovered for 600 ms.

**Then** the help card contains "Makes a matching copy on the other side".
<!-- file: prose.md -->
**Requirement.** Mirror makes a matching copy on the other side of a plane, a flat face or the middle plane of a part, such as a rail. The middle plane is taken from the part's size, so a longer rail moves the copy. The copy is an exact mirror image and nothing more: holes stay holes of the same size. It follows the original until the member switches Keep linked off; it then keeps its present shape and can no longer be linked again (assumed). The tooltip says "Makes a matching copy on the other side".

**Rationale.** Earlier drafts made Mirror change the part, which surprised members (UF-13 in SRC-18#p32). Left and right parts that drift apart are a common mistake when copies are not linked.

**Verification.** Positions and volumes after changes.
