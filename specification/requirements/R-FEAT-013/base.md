---
id: R-FEAT-013
title: Hollow a body
status: active
version: 0.2.0
rev: 0
page: REQ.FEAT
slot: reqs
order: 13
requires: [R-HIST-005, R-FEAT-009]
source: [F-FEAT-4.AC1, F-FEAT-4.AC6]
constrained_by: [A-EVAL-1, A-KERN-1, A-UI-1, A-REND-1]
design: [SCR-MODEL-07.E1, SCR-MODEL-07.E2, SCR-MODEL-07.E3, SCR-MODEL-07.E5, SCR-MODEL-07.S1, SCR-MODEL-07.S2, SCR-MODEL-07.I2]
hash: bf624fce4da0
pins: [specification@0.19.8]
---

C1: A-EVAL-1 MUST hollow a body to a wall measured at right angles to each face, inwards or outwards, and remove the picked faces.
C2: A-EVAL-1 MUST make a closed hollow space when no face is picked.
C3: A-EVAL-1 MUST return an error with the thinnest place when the wall does not fit, and find the largest wall that does as in R-HIST-010.
C4: A-UI-1 MUST open a section through the middle of the body while Shell is open, show the wall size in it, and restore the earlier view afterwards.
V1: The storage bin is hollowed and its volume and walls measured.
<!-- file: TC-1.md -->
---
id: TC-1
title: Storage bin
verifies: [C1]
---

GoogleTest.

**Given** an 83.5 × 41.5 × 21 mm block with 4 mm vertical corners.

**When** it is shelled with wall = 1.2 and the top open.

**Then** the volume is 9,829.079 mm³ (± 0.05), and rays through each wall and the floor measure 1.2 mm (± 0.001).
<!-- file: TC-2.md -->
---
id: TC-2
title: Outside and closed
verifies: [C1, C2]
---

GoogleTest.

**Given** a 40 × 30 × 20 mm box.

**When** it is shelled 2 mm inside without open faces; then 2 mm outside with the top open.

**Then** the first has a volume of 24,000 − 36 × 26 × 16 = 9,024 mm³ and two closed surfaces; in the second the hollow is exactly 40 × 30 mm.
<!-- file: TC-3.md -->
---
id: TC-3
title: Too thick
verifies: [C3]
---

GoogleTest.

**Given** a body with a 5 mm wide tongue.

**When** it is shelled with 3 mm.

**Then** the error names the tongue's side face; the suggested wall lies from 2.3 to 2.5 mm and builds.
<!-- file: TC-4.md -->
---
id: TC-4
title: Section
verifies: [C4]
---

Qt Test.

**Given** a box seen in isometric view.

**When** Shell is opened, 2 typed, and OK clicked.

**Then** while the tool is open a section with "2 mm" is shown; afterwards the isometric view without a section is back.
<!-- file: prose.md -->
**Requirement.** Shell removes the picked faces and hollows the rest to an even wall, measured at right angles to each face, on the inside or the outside of the original surface. Without a picked face it makes a closed hollow space. If the wall is too thick, the thinnest place is marked and the largest wall that fits is offered. While the tool is open a section through the middle shows the wall and its size; closing the tool brings back the earlier view.

**Rationale.** A hollow body looks solid from outside, so the section opens by itself (SRC-24#p7).

**Verification.** Volume by hand and rays through the walls.
