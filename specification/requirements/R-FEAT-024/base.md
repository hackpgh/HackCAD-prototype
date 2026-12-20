---
id: R-FEAT-024
title: Cut a socket shaped like the part it holds
status: active
version: 0.2.0
rev: 0
page: REQ.FEAT
slot: reqs
order: 24
requires: [R-FEAT-023, R-FEAT-002]
source: [F-FEAT-8.AC1, F-FEAT-8.AC5, F-FEAT-8.C3]
constrained_by: [A-EVAL-1, A-KERN-1, A-UI-1, M-FEAT-1]
design: [SCR-MODEL-05.E7]
hash: 7b29acff4100
pins: [specification@0.19.8]
---

C1: A-EVAL-1 MUST cut a pocket with the outline of the picked part where it crosses the picked face, enlarged by the fit on every side, to the given depth.
C2: A-EVAL-1 MUST leave out inner holes of the part's outline, so that a hollow rail gives one open pocket, unless the member asks to keep them.
C3: A-EVAL-1 MUST place the pocket where the part is, and move and resize it with the part.
C4: A-EVAL-1 MUST keep corners of the pocket sharp for printed parts and at least as round as the tool's radius for milled ones.
C5: A-EVAL-1 MUST return an error when the part does not cross the face's plane, or the pocket leaves a wall thinner than 0.4 mm, and name the place.
V1: The rail socket of the slider is measured.
<!-- file: TC-1.md -->
---
id: TC-1
title: Rail socket
verifies: [C1, C2]
---

GoogleTest.

**Given** a 20 × 40 V-slot rail that ends inside an 80 × 60 × 20 mm block, printer.slip = 0.2.

**When** a 10 mm deep socket with Slip is cut.

**Then** the distance between rail and pocket is 0.2 mm (± 0.005) at 100 points round the outline, the pocket is 10 mm deep, and no core stands in the rail's centre hole.
<!-- file: TC-2.md -->
---
id: TC-2
title: Another rail
verifies: [C3]
---

GoogleTest.

**Given** the socket of TC-1.

**When** the rail is changed to 2020 and moved by 5 mm.

**Then** the pocket has the 2020 outline at the new place.
<!-- file: TC-3.md -->
---
id: TC-3
title: Milled and refused
verifies: [C4, C5]
---

GoogleTest.

**Given** a square 10 mm bar; a block milled with a 1/8 in bit; a block that ends 0.2 mm beside the pocket; a bar that stops before the face.

**When** a socket is cut in each.

**Then** the milled pocket has corners of 1.5875 mm radius that the bar clears; the other two are refused with the wall's place and with "The part does not reach this face".
<!-- file: prose.md -->
**Requirement.** With Socket, Extrude cuts a pocket that has the shape of another part, at the place where that part is. The member picks the part, the depth and the fit. The pocket follows the part's outer outline, larger on all sides by the fit; holes inside the outline, such as those of a hollow rail, are left out unless they are wanted. If the part is moved or exchanged, the pocket follows. Milled pockets get corners with at least the radius of the tool. A part that does not reach the face, or a pocket that leaves less than 0.4 mm of wall (assumed), is refused with the place.

**Rationale.** Tracing a V-slot rail by hand takes many dimensions and is wrong as soon as the rail changes (SRC-27#p7).

**Verification.** Distances between rail and pocket.
