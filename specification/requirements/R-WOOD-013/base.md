---
id: R-WOOD-013
title: Turning profile and revolved leg
status: active
version: 0.2.0
rev: 0
page: REQ.WOOD
slot: reqs
order: 13
source: [F-WOOD-5.C1, F-WOOD-5.C2, F-WOOD-5.C3, F-WOOD-5.AC1, F-WOOD-5.AC2]
constrained_by: [A-SOLV-1, A-EVAL-1, A-UI-1, A-REND-1, M-SKT-1]
design: [SCR-WOOD-06.E1, SCR-WOOD-06.E2, SCR-WOOD-06.E3, SCR-WOOD-06.E4, SCR-WOOD-06.E5, SCR-WOOD-06.S1, SCR-WOOD-06.S2, SCR-WOOD-06.S3, SCR-WOOD-06.I1, SCR-WOOD-06.I2, SCR-WOOD-06.A1, SCR-WOOD-06.I3]
requires: [R-WOOD-003]
hash: 94af6aaf44a7
pins: [specification@0.21.3]
---

C1: A-EVAL-1 MUST start a turning profile on a face of a square blank with a fixed centre line along the blank's axis, and on a plane through that axis.
C2: A-SOLV-1 MUST solve a diameter dimension as twice the distance from a point to the centre line, and a station as its distance along the line from the top end.
C3: A-REND-1 MUST draw the mirrored other half, dashed and faint, at every change of the sketch.
C4: A-EVAL-1 MUST revolve the closed half outline a full turn and keep only what lies inside the blank.
C5: A-EVAL-1 MUST keep the blank's square section above the given station and the revolved shape below it; an empty field turns the whole length.
C6: A-UI-1 MUST mark a diameter larger than the blank's side, an outline that crosses the centre line and an open outline, and disable Revolve leg until they are repaired.
C7: A-EVAL-1 MUST keep the link to the stock, and list the part with the size of its blank.
V1: The coffee table's leg has its five diameters at their stations, a square top and the right volume.
<!-- file: TC-1.md -->
---
id: TC-1
title: The coffee table's leg
verifies: [C1, C2, C4, C5]
---

GoogleTest.

**Given** a blank 2 1/4 × 2 1/4 × 18 1/4 in and an outline with Ø2 at 5 1/2, Ø1 1/2 at 6 1/2, Ø1 7/8 at 7 1/2, Ø1 1/8 at 17 and Ø1 3/8 at 18 1/4 from the top, and Keep square above 5,
**when** it is revolved,
**then** a section at 2 in is a square of 2 1/4, sections at the five stations are circles of those diameters ± 0.001, and the outer box is that of the blank. (The stations are the test's own: the tutorial gives diameters only.)
<!-- file: TC-2.md -->
---
id: TC-2
title: All round
verifies: [C5, C7]
---

GoogleTest.

**Given** the same blank and a straight outline of Ø2,
**when** Keep square above is empty,
**then** the body is a cylinder of volume π × 1² × 18.25 in³ ± 0.1 %, and the cut list shows 2 1/4 × 2 1/4 × 18 1/4.
<!-- file: TC-3.md -->
---
id: TC-3
title: Sketching it
verifies: [C3, C6]
---

Qt Test.

**Given** the turning sketch,
**when** the test draws a line, types Ø1 1/2 for it, then Ø2 1/2, then moves a point across the centre line,
**then** the line is 3/4 in from the centre line with a ghost on the other side; the next two states show "The blank is 2 1/4 in" and "Stay on one side of the centre line", with Revolve leg disabled.
<!-- file: prose.md -->
**Requirement.** Turning profile opens a sketch on a plane through the middle of a square blank, with a fixed centre line. The member draws half the outline; the other half appears as a faint dashed ghost. Dimensions are diameters, measured across the full leg, and stations, measured from the top. Revolve leg turns the outline around the line and keeps only what is inside the blank. With a station in Keep square above, the blank stays square above it and is round below. A diameter larger than the blank, an outline that crosses the line, or one that is not closed is marked, and has to be repaired first. The leg remains a part cut from its blank, so the cut list shows the blank's size.

**Rationale.** A turner works with callipers and stations (SRC-26#p6). Before UF-48, members had to think of an intersection themselves.

**Verification.** GoogleTest for the shape, Qt Test for the sketch.
