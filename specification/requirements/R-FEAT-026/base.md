---
id: R-FEAT-026
title: Run a profile around picked edges
status: active
version: 0.2.0
rev: 0
page: REQ.FEAT
slot: reqs
order: 26
requires: [R-FEAT-006, R-FEAT-010, R-FEAT-023]
source: [F-FEAT-9.AC1, F-FEAT-9.AC2, F-FEAT-9.AC3, F-FEAT-9.AC4]
constrained_by: [A-EVAL-1, A-KERN-1, A-UI-1, M-FEAT-1, A-DOC-1]
design: [SCR-MODEL-12.E1, SCR-MODEL-12.E2, SCR-MODEL-12.E3, SCR-MODEL-12.E4, SCR-MODEL-12.E5, SCR-MODEL-12.E6, SCR-MODEL-12.S2, SCR-MODEL-12.S3]
hash: 32f5f722c76d
pins: [specification@0.19.8]
---

C1: A-EVAL-1 MUST sweep a closed sketch profile along one or more chains of picked edges as Cut, Join or New body.
C2: A-EVAL-1 MUST place the profile's origin on the edge, with its X axis in the face the edge bounds and its Y axis along the other face, and turn it over with Upside down and Other side.
C3: A-EVAL-1 MUST mitre sharp corners, and turn the profile round the corner's axis where the edges are joined by an arc.
C4: A-EVAL-1 MUST offset the whole profile by the gap of the chosen fit and by the inset.
C5: A-DOC-1 MUST store a reference to the profile's sketch, so that all steps that use it follow one change.
C6: A-EVAL-1 MUST return an error for an open profile and for a corner that is too tight for the profile, and name the corner.
V1: The Gridfinity cell, foot and lip are made from one profile and put together.
<!-- file: TC-1.md -->
---
id: TC-1
title: Gridfinity cell
verifies: [C1, C2, C3]
---

GoogleTest.

**Given** a 42 × 42 × 5 mm block with 4 mm corners, and a stepped profile 4.65 mm high with slopes of 0.7 and 2.15 mm at 45° and 1.8 mm upright between them.

**When** it is run round the top loop as Cut.

**Then** the result is one closed solid; sections through the middle of all four sides are equal within 0.001 mm; in the corners the slope measured radially is 45° (± 0.1°).
<!-- file: TC-2.md -->
---
id: TC-2
title: Matching foot
verifies: [C4, C5]
---

GoogleTest.

**Given** the cell, and the foot made from the same sketch with Clearance (0.25 mm).

**When** the foot is placed in the cell; then the upright part becomes 2.3 mm.

**Then** the gap is 0.25 mm (± 0.005) on slopes and upright parts; after the change both have the new height and the same gap.
<!-- file: TC-3.md -->
---
id: TC-3
title: Lip, sharp corners, errors
verifies: [C1, C2, C3, C6]
---

GoogleTest.

**Given** a bin's top loop; a box with sharp corners; an open profile; a profile 5 mm wide at an inner corner of 2 mm radius.

**When** the profile is joined Upside down to the bin; run round the box; the last two are tried.

**Then** the lip is one body with the bin; the box has four mitred corners; the last two give open_profile and corner_too_tight with the corner's name.
<!-- file: prose.md -->
**Requirement.** The member picks a profile sketch and the edges, and the shape runs round them as a cut, a join or a new body. The profile's zero point lies on the edge; it can be turned upside down or to the other side, and moved away from the edge by an inset. Sharp corners are mitred; rounded ones are followed. With a fit, the whole profile moves by the gap. All steps that use the same sketch change with it, so a cell, its foot and the stacking lip always match. An open profile, or one that is too wide for a corner, is refused and the corner is shown.

**Rationale.** Roundovers, ogees, stacking lips and bases are one job: a shape along an edge. The separate sweep needs a plane and a path that members find hard to set up (SRC-15#p22, SRC-25#p5).

**Verification.** Sections through the sides and corners.
