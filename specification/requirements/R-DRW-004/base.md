---
id: R-DRW-004
title: Dimensions by clicking edges
status: active
version: 0.2.0
rev: 0
page: REQ.DRW
slot: reqs
order: 4
source: [F-DRW-1.C4, F-DRW-1.C6, F-DRW-1.AC4, F-DRW-1.AC5]
constrained_by: [A-DRW-1, A-NAME-1, A-UI-1, M-DRW-1]
design: [SCR-DRAW-01.I2, SCR-DRAW-01.I8, SCR-DRAW-01.S3, SCR-DRAW-01.A1, UXR-DRAW-001]
requires: [R-DRW-002]
hash: 2e11875fc2b0
pins: [specification@0.12.6]
---

C1: A-UI-1 MUST create, from the picked geometry, a length for one straight edge, a diameter for a full circle, a radius for an arc, a distance for two parallel edges or two points, and an angle for two edges that are not parallel.
C2: A-DRW-1 MUST measure the model and not the paper, so that a dimension's value does not depend on the view's scale.
C3: A-DRW-1 MUST attach each dimension to persistent names of the model's edges or vertices, and show the new value on the same geometry after a rebuild.
C4: A-DRW-1 MUST keep a dimension whose geometry is gone, drawn in amber with its last value, and leave it out of exports until it is repaired or removed.
C5: A-DRW-1 MUST draw every dimension in the Standard style, with text 3.5 mm high, whatever the member's viewport style is.
C6: A-DRW-1 MUST show values in the document's units: fractions to 1/32 in for woodworking, three decimals in inches or millimetres for machining, and up to two decimals in millimetres otherwise.
C7: A-DRW-1 MUST refuse a dimension in an isometric view and say "Dimension a flat view instead".
V1: Each kind of pick gives the right value, values follow the model, and lost ones are amber.
<!-- file: TC-1.md -->
---
id: TC-1
title: What each pick gives
verifies: [C1, C2]
---

Qt Test.

**Given** a 60 × 40 plate with a Ø8 hole, one corner filleted 5 and one edge at 30°, drawn at 1:2,
**when** the test picks the 60 edge, the hole, the fillet, the two 40 edges and the sloping edge with the base,
**then** the dimensions read 60, Ø8, R5, 60 and 30°.
<!-- file: TC-2.md -->
---
id: TC-2
title: Following and losing an edge
verifies: [C3, C4]
---

GoogleTest.

**Given** dimensions on the plate's width and on the hole,
**when** the width becomes 75 and the hole is suppressed,
**then** the width reads 75 on the same edge, the hole's dimension is amber with Ø8 and missing from the exported sheet, and un-suppressing the hole clears it.
<!-- file: TC-3.md -->
---
id: TC-3
title: Standard style and units
verifies: [C5, C6]
---

GoogleTest.

**Given** a member using the Guided style, and a width driven by `plate_w` = 0.71 in,
**when** it is drawn in a woodworking and in a machining document,
**then** the labels are 23/32 and 0.710, without the parameter name, 3.5 mm high.
<!-- file: TC-4.md -->
---
id: TC-4
title: Not in isometric views
verifies: [C7]
---

Qt Test.

**Given** a sheet with an isometric view,
**when** the test clicks an edge in it with Dimension active,
**then** no dimension is made and the hint bar shows "Dimension a flat view instead".
<!-- file: prose.md -->
**Requirement.** Click one straight edge for its length, a circle for its diameter, an arc for its radius, two parallel edges or two points for a distance, or two other edges for an angle. The value is that of the real part, at any scale. It stays attached to the same edge when the model changes. If that edge disappears, the dimension turns amber with its last value, and is left out of exports until the member picks another edge or removes it. Sheets always use the Standard style, with 3.5 mm text. Numbers are fractions to 1/32 in for woodworking, three decimals for machining, and up to two decimals in millimetres otherwise. Isometric views cannot be dimensioned, because lengths in them are not true.

**Rationale.** Leaving amber dimensions out of exports is assumed: a wrong size on paper is worse than a missing one, and the export says how many were left out. Text height is assumed, from ISO 3098's series.

**Verification.** Qt Test for picking, GoogleTest for values and attachment.
