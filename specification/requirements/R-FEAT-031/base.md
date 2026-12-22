---
id: R-FEAT-031
title: Join two bodies with a living hinge
status: active
version: 0.2.0
rev: 0
page: REQ.FEAT
slot: reqs
order: 31
requires: [R-FEAT-009]
source: [F-FEAT-12.AC4, F-FEAT-12.C2, F-FEAT-12.C6]
constrained_by: [A-EVAL-1, A-KERN-1, A-PROF-1, A-UI-1]
design: [SCR-MODEL-15.E2, SCR-MODEL-15.S1, SCR-MODEL-15.S2]
hash: 81bde08ff456
pins: [specification@0.20.9]
---

C1: A-EVAL-1 MUST join two bodies that lie side by side by a strip of the given thickness over the gap between them, along the whole shared edge or a given width.
C2: A-EVAL-1 MUST round the strip into both bodies with a radius equal to its thickness.
C3: A-EVAL-1 MUST refuse a thickness below the printer's smallest wall (the nozzle width), and name that value.
C4: A-EVAL-1 MUST refuse a gap that is too small to fold to 180°, less than 3.2 × thickness, and name the smallest gap.
C5: A-EVAL-1 MUST return one body, and lay the strip on the side of the print bed when the bodies share a bottom plane.
V1: A box with a lid is joined, and the strip is measured.
<!-- file: TC-1.md -->
---
id: TC-1
title: Box and lid
verifies: [C1, C2, C5]
---

GoogleTest.

**Given** two 60 × 40 mm shells on the bed, 2 mm apart.

**When** a hinge of 0.5 mm is added.

**Then** there is one closed body; the strip is 0.5 mm thick, 60 mm long, lies at Z 0 and has 0.5 mm radii at its roots.
<!-- file: TC-2.md -->
---
id: TC-2
title: Too thin, too narrow
verifies: [C3, C4]
---

GoogleTest.

**Given** the same shells and a 0.4 mm nozzle.

**When** thickness 0.3 is used; then 0.8 with a 2 mm gap.

**Then** the first is refused and names 0.4 mm; the second names a gap of 2.56 mm.
<!-- file: prose.md -->
**Requirement.** Two bodies that lie side by side are joined by a thin strip that bends. The member gives thickness and gap; the defaults are 0.5 mm and 2 mm (assumed). The strip is rounded into both bodies so that it does not tear at the root, and it lies flat on the bed side when the bodies share a bottom. A strip thinner than the nozzle width is refused: "Thinnest this printer can make is 0.4 mm". The gap must be at least 3.2 times the thickness (assumed, about half a circle around the strip) so that the hinge can fold shut. The result is one body. The panel notes that PETG, PP or TPU last longer here than PLA.

**Rationale.** The limits depend on the printer, and a hinge that cannot fold is noticed only after printing (SRC-18#p33).

**Verification.** Measurements and refusals.
