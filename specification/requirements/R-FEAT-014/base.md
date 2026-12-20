---
id: R-FEAT-014
title: Make a shell with two layers
status: active
version: 0.2.0
rev: 0
page: REQ.FEAT
slot: reqs
order: 14
requires: [R-FEAT-013]
source: [F-FEAT-4.AC2, F-FEAT-4.AC3]
constrained_by: [A-EVAL-1, A-KERN-1, A-UI-1, M-BODY-1]
design: [SCR-MODEL-07.E4, SCR-MODEL-07.A1]
hash: b0fec1a55a84
pins: [specification@0.19.8]
---

C1: A-EVAL-1 MUST make, with two layers, an outer wall, a gap and an inner liner of the given sizes, each measured at right angles to the surface.
C2: A-EVAL-1 MUST join the layers by the given number of ribs (0 to 12), evenly spaced round the body under the face opposite the opening, with a rib thickness equal to the liner.
C3: A-EVAL-1 MUST return one body when there is at least one rib, and the two bodies Outer and Liner when there is none.
C4: A-EVAL-1 MUST offer the extent "Through all layers" for a cut, which goes through outer wall, gap and liner with the same section.
C5: A-EVAL-1 MUST return an error when wall, gap and liner together do not fit, and name the sum.
V1: The toaster's two-layer shell is measured with rays.
<!-- file: TC-1.md -->
---
id: TC-1
title: Toaster shell
verifies: [C1, C2, C3]
---

GoogleTest.

**Given** a 90 × 60 × 70 mm box, bottom open.

**When** it is shelled with wall 2, gap 1.5, liner 1.2 and 4 ribs; then with 0 ribs.

**Then** a ray through the front 20 mm above the base crosses 2 mm of material, 1.5 mm of air and 1.2 mm of material (± 0.001); the first result is one body, the second two bodies named Outer and Liner.
<!-- file: TC-2.md -->
---
id: TC-2
title: Slot through both
verifies: [C4]
---

GoogleTest.

**Given** the first result.

**When** a 4 × 38 mm slot on the front is cut Through all layers.

**Then** both layers have an opening of the same size in line, and the back is not cut.
<!-- file: TC-3.md -->
---
id: TC-3
title: No room
verifies: [C5]
---

GoogleTest.

**Given** a 9 mm wide box.

**When** it is shelled with wall 2, gap 1.5 and liner 1.2.

**Then** the error names 4.7 mm per side and 9 mm of width.
<!-- file: prose.md -->
**Requirement.** With Layers set to 2, Shell makes an outer wall and an inner liner with a gap between them. Ribs join the two, spaced evenly under the closed end opposite the opening and as thick as the liner (position and thickness are assumed). With at least one rib the result is one body; with none it is two, named Outer and Liner. A cut can go "Through all layers", so that a slot lines up in both. If the three sizes together do not fit, the sum is named.

**Rationale.** In the toaster the outer layer carries the finish and the liner carries the motor clip and the lights, so clips do not show through (SRC-24#p7, SRC-24#p8).

**Verification.** Rays through the walls and a count of bodies.
