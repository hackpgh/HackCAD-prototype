---
id: R-FEAT-012
title: Blend corners smoothly
status: active
version: 0.2.0
rev: 0
page: REQ.FEAT
slot: reqs
order: 12
requires: [R-FEAT-010]
source: [F-FEAT-3.AC3, F-FEAT-3.AC6]
constrained_by: [A-KERN-1, A-EVAL-1, A-UI-1]
design: [SCR-MODEL-06.E6, SCR-MODEL-06.S2, SCR-MODEL-06.S3]
hash: cc699eddf9fe
pins: [specification@0.12.6]
---

C1: A-KERN-1 MUST, with Smooth blend, fill each corner where three or more rounds meet with one face that joins every neighbouring round within 0.5° and 0.001 mm.
C2: A-KERN-1 MUST make the standard corner when Smooth blend is off.
C3: A-KERN-1 MUST return which edge or corner fails, the radius asked for, and the size of the neighbouring face that limits it.
C4: A-EVAL-1 MUST report a smooth blend that cannot be built as its own error, so that the standard corner can be offered as a fix.
V1: The toaster's top is rounded, and the angle between neighbouring faces is measured along the corner patches.
<!-- file: TC-1.md -->
---
id: TC-1
title: Toaster top
verifies: [C1, C2]
---

GoogleTest.

**Given** the 90 × 60 × 70 mm body with 8 mm vertical corners.

**When** the top loop is rounded with 12 mm with Smooth blend; then with Standard.

**Then** there are four corner patches; at 20 points on each border the normals differ by less than 0.5°; the solid is closed. With Standard the result is closed or reports the failing corner.
<!-- file: TC-2.md -->
---
id: TC-2
title: What went wrong
verifies: [C3, C4]
---

GoogleTest.

**Given** a box with a 3 mm wall; a kernel adapter in which the blend fails but the standard corner works.

**When** a radius of 5 mm is used on an edge of the wall; a blend is asked for in the second case.

**Then** the first error holds the edge's name, 5 mm and 3 mm. The second has code blend_failed, and the first suggested fix is "Use standard corners", which builds.
<!-- file: prose.md -->
**Requirement.** Where three or more rounds meet, for example two 12 mm rounds on top and an 8 mm vertical corner, the standard corner is pinched. Smooth blend fills it with one patch that joins every neighbour without a visible edge (within 0.5° and 0.001 mm; assumed). If a round cannot be built, the error names the edge or corner, the radius and the neighbouring size that limits it; the error coach turns that into "Too large for this edge · Try 1.5 mm". If only the blend fails, the standard corner is offered.

**Rationale.** The toaster's look depends on it (SRC-24#p6), and a pinched corner prints with a seam.

**Verification.** Angles along the borders of the patches.
