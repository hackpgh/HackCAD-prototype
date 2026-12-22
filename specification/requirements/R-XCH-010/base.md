---
id: R-XCH-010
title: Write DXF files
status: active
version: 0.2.0
rev: 0
page: REQ.XCH
slot: reqs
order: 10
source: [F-XCH-4.AC1, F-XCH-4.C1, F-XCH-4.C2, F-XCH-4.C3, SRC-15#p52]
constrained_by: [A-XCH-1]
design: [DLG-EXPORT-02.E2, UC-EXPORT-02]
hash: c8119fc2fb76
pins: [specification@0.20.9]
---

C1: A-XCH-1 MUST write ASCII DXF in the 2000 form (AC1015) by default and R12 (AC1009) when chosen, from a flat face, a sketch or a drawing sheet.
C2: A-XCH-1 MUST write coordinates in millimetres at true size, and `$INSUNITS` 4 (millimetres) in the header.
C3: A-XCH-1 MUST write lines, arcs and circles as LINE, ARC and CIRCLE.
C4: A-XCH-1 MUST write splines and ellipses as SPLINE and ELLIPSE in the 2000 form, or as polylines within 0.01 mm when chosen and always in R12.
C5: A-XCH-1 MUST put each operation on its own layer with the name and colour from the export profile.
C6: A-XCH-1 MUST place a face flat in the XY plane as seen from outside, with its lower left corner at the origin.
C7: A-XCH-1 MUST leave construction lines, references and constraints out.
V1: An independent DXF reader opens the file without an error and has the expected size.
<!-- file: TC-1.md -->
---
id: TC-1
title: A plate in both versions
verifies: [C1, C2, C3, C5]
---

GoogleTest, core, and an independent DXF reader in CI.

**Given** a 100 × 60 mm plate with 5 mm corner radii and two 6 mm holes, using the "Plain" profile with the layers CUT and ENGRAVE, and a line marked Engrave.
**When** its face is exported in both versions.
**Then** the versions are AC1015 and AC1009; both open in the reader without an error; `$INSUNITS` is 4; the extents are 100 × 60; layer CUT holds 4 LINE, 4 ARC and 2 CIRCLE; and ENGRAVE holds 1 LINE.
<!-- file: TC-2.md -->
---
id: TC-2
title: Curves
verifies: [C4, C7]
---

GoogleTest, core.

**Given** a sketch with one spline, one ellipse, a construction circle and a reference overlay.
**When** it is exported in the 2000 form, with "polylines", and in R12.
**Then** the first has one SPLINE and one ELLIPSE; the others have only polylines that deviate by at most 0.01 mm; and none contains the construction circle or the reference.
<!-- file: TC-3.md -->
---
id: TC-3
title: Faces in any direction
verifies: [C6]
---

GoogleTest, core.

**Given** an L-shaped face on the bottom and one on a slanted side of a body.
**When** each is exported.
**Then** all z values are 0, the lower left corner of the extents is (0, 0), and the L has the same handedness as when the face is viewed from outside.
<!-- file: prose.md -->
**Requirement.** A flat face, a sketch or a drawing sheet exports as ASCII DXF, in the 2000 form (the default, assumed) or the older R12. Sizes are in millimetres at true scale, and the header says so. Lines, arcs and circles stay what they are. Splines and ellipses are kept in the 2000 form; in R12, or if chosen, they become short straight pieces within 0.01 mm (assumed). Each operation is on its own layer, with its name and colour from the export profile. A face is laid flat as seen from outside, with its lower left corner at the origin (assumed). Construction lines and references are not exported.

**Rationale.** True arcs give a smooth cut, and a wrong or missing unit is the classic cause of parts cut 25.4 times too large (SRC-15#p52).

**Verification.** GoogleTest, and an independent DXF reader in CI.
