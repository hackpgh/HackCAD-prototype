---
id: R-WOOD-015
title: Inlay pocket and insert
status: active
version: 0.2.0
rev: 0
page: REQ.WOOD
slot: reqs
order: 15
source: [F-WOOD-6.C1, F-WOOD-6.C2, F-WOOD-6.C3, F-WOOD-6.AC1, F-WOOD-6.AC2, F-WOOD-6.AC3]
constrained_by: [A-EVAL-1, A-KERN-1, A-UI-1, M-FEAT-1]
design: [SCR-WOOD-07.E1, SCR-WOOD-07.E2, SCR-WOOD-07.E3, SCR-WOOD-07.E4, SCR-WOOD-07.E5, SCR-WOOD-07.S1, SCR-WOOD-07.S2, SCR-WOOD-07.I1, SCR-WOOD-07.I2, SCR-WOOD-07.A1]
requires: [R-WOOD-002, R-FAB-001]
hash: 89c6ec576912
pins: [specification@0.21.3]
---

C1: A-EVAL-1 MUST make from one closed shape on a face a pocket of the given depth, 1/8 in by default, and an insert body from the chosen stock, as one history feature.
C2: A-EVAL-1 MUST make the insert smaller than the pocket on every side by the fit: Tight 0.002 in, Standard 0.005 in, Loose 0.010 in; Standard is the default and the number can be changed.
C3: A-EVAL-1 MUST round the inside corners of the pocket, and the outside corners of the insert that go into them, to the radius of the smallest bit, and do the same for the insert's inside corners and the pocket's outside ones.
C4: A-EVAL-1 MUST choose as smallest bit the largest straight bit from 1/4, 1/8 and 1/16 in diameter that reaches every part of the shape, and let the member choose another.
C5: A-EVAL-1 MUST mark the parts of the shape that the chosen bit cannot reach.
C6: A-EVAL-1 MUST give the insert the thickness of its stock, at least the pocket's depth, the process cnc, and the pocket the operation type pocket.
C7: A-EVAL-1 MUST update both bodies when the shape, its place or the fit changes.
C8: A-UI-1 MUST show each fit by its word and its number, show the bit and the corner it leaves on hover of the radius, and refuse an open shape with its gap marked.
V1: The compass rose gives a 1/8 in pocket and an insert 0.005 in smaller on each side with R1/16 corners in both, and both follow the shape.
<!-- file: TC-1.md -->
---
id: TC-1
title: Pocket and insert of a star
verifies: [C1, C2, C3, C6]
---

GoogleTest.

**Given** a four-pointed star 6 in across on a 3/4 in walnut panel, with the bit set to 1/8 in, Standard and maple 1/8 in,
**when** the inlay is made,
**then** the pocket is 1/8 deep; its smallest inside radius is 1/16; every point of the insert's outline is 0.005 ± 0.0005 in inside the pocket's; the insert is 1/8 thick, from maple and marked cnc.
<!-- file: TC-2.md -->
---
id: TC-2
title: Which bit
verifies: [C4, C5]
---

GoogleTest.

**Given** a 1 in wide ring segment, and a shape with a neck 3/32 in wide,
**when** the bit is chosen automatically, and then 1/8 is forced for the second,
**then** 1/4 in is chosen for the first and 1/16 in for the second, and the forced choice marks the neck.
<!-- file: TC-3.md -->
---
id: TC-3
title: Both follow
verifies: [C7]
---

GoogleTest.

**Given** the star,
**when** it is scaled to 5 in and the fit set to Loose,
**then** pocket and insert are both updated, with 0.010 in between them on every side.
<!-- file: TC-4.md -->
---
id: TC-4
title: Words, numbers and an open shape
verifies: [C8]
---

Qt Test.

**Given** the Inlay panel with the star, and with an outline open by 0.05 in,
**when** the choices are read and the radius hovered,
**then** they read "Tight (glue-in) · 0.002 in", "Standard · 0.005 in" and "Loose · 0.010 in"; a picture of the bit appears; and the open outline shows "The shape is not closed" with OK disabled.
<!-- file: TC-M1.md -->
---
id: TC-M1
title: In wood
verifies: [C2, C3]
---

Manual, on the Shapeoko.

Cut a 2 in star in walnut and maple with each fit. Standard must go in by hand with light taps and show no gap wider than 0.010 in. Note the best values for Tight and Loose in the space's presets.
<!-- file: prose.md -->
**Requirement.** Inlay makes two things from one closed shape: a pocket, 1/8 in deep unless changed, and an insert from another wood. The insert is smaller all round by the fit: Tight (glue-in) 0.002 in, Standard 0.005 in or Loose 0.010 in. A round bit cannot cut a sharp inside corner, so corners are rounded the same way in both parts, to the radius of the bit. HackCAD uses the largest bit of 1/4, 1/8 and 1/16 in that reaches everywhere in the shape; for the compass rose that is the 1/8 in bit, which leaves corners of R1/16. Hovering the radius shows a picture of the bit and the corner. Places the bit cannot reach are marked. Both parts are marked CNC, and both change with the shape.

**Rationale.** Standard 0.005 in and R1/16 are from SRC-26#p15. The numbers for Tight and Loose and the list of bits are assumed; try them in scrap with the space's bits and correct the presets.

**Verification.** GoogleTest on offsets and radii; a manual check on the CNC.
