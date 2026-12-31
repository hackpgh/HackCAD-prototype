---
id: R-CAM-019
title: Export a side with layers by depth
status: active
version: 0.2.0
rev: 0
page: REQ.CAM
slot: reqs
order: 19
source: [F-CAM-1.AC6, F-CAM-1.C6]
constrained_by: [A-XCH-1, A-CAM-1]
design: [SCR-CAM-01.E8]
requires: [R-CAM-017]
hash: af23e11cb811
pins: [specification@0.21.4]
---

C1: A-XCH-1 MUST write one DXF or SVG file per setup, with the outlines as that side is seen from above and the setup's zero as the origin.
C2: A-XCH-1 MUST put outlines of different operations or depths on different layers named operation-depth-unit, such as POCKET-9.525MM, and through cuts on OUTLINE-THROUGH.
C3: A-XCH-1 MUST write finished outlines, not toolpaths, and the pin holes on a layer of their own named PINS.
C4: A-XCH-1 MUST refuse to write an outline that is open by more than 0.001 mm.
C5: A-XCH-1 MUST name the operation.
V1: Both files of the router table, opened in another program, line up on the pin holes.
<!-- file: TC-1.md -->
---
id: TC-1
title: The router table as DXF
verifies: [C1, C2, C3]
---

**Runner.** GoogleTest (core)

**Given** the two-setup job with a 9.525 mm T-track pocket.

**When** both sides are exported in mm.

**Then** two files result; A holds POCKET-9.525MM and PINS, B holds the recess mirrored about the X centre line, PINS and OUTLINE-THROUGH, and every outline is closed.
<!-- file: TC-2.md -->
---
id: TC-2
title: An open outline
verifies: [C4, C5]
---

**Runner.** GoogleTest (core)

**Given** an operation made from a sketch with a 0.2 mm gap.

**When** the side is exported.

**Then** no file is written, and the operation and the gap's place are named.
<!-- file: prose.md -->
**Requirement.** Members who use other CAM software can take each side as a drawing whose layers say how deep to cut.

- The importer and exporter must write one DXF or SVG file per setup, with the outlines as that side is seen from above and the setup's zero as the origin.
- The importer and exporter must put outlines of different operations or depths on different layers named operation-depth-unit, such as POCKET-9.525MM, and through cuts on OUTLINE-THROUGH.
- The importer and exporter must write finished outlines, not toolpaths, and the pin holes on a layer of their own named PINS.
- The importer and exporter must refuse to write an outline that is open by more than 0.001 mm, and must name the operation.

**Rationale.** Per-side export with depth layers is a Must (MX-3, SRC-15#p20). The closing tolerance is the export pipeline's (SRC-15#p52).

**Verification.** GoogleTest reads the files back with a separate reader. Both files of the router table, opened in another program, line up on the pin holes.
