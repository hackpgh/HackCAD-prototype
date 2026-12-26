---
id: R-FAB-002
title: Reference bodies stay out of everything that is made
status: active
version: 0.2.0
rev: 0
page: REQ.FAB
slot: reqs
order: 2
source: [F-FAB-1.C2, F-FAB-1.AC3]
constrained_by: [A-XCH-1, A-WOOD-1, A-PRT-1, A-KERN-1, A-DOC-1, M-BODY-1]
design: [SCR-WOOD-09.S1]
requires: [R-FAB-001]
hash: fc89544ab64e
pins: [specification@0.21.1]
---

C1: A-XCH-1 MUST leave ref and bought bodies out of every STL, 3MF, DXF, SVG and by-process export, unless the member selected that body by hand for a single-body export.
C2: A-WOOD-1 MUST leave every body that is not cut out of the cut list, the lumber order, the sheet layout and the plans' part pages.
C3: A-PRT-1 MUST leave every body that is not print off the plates and out of the filament estimate.
C4: A-KERN-1 MUST include ref bodies in overlap checks and distance measurements.
C5: A-DOC-1 MUST leave ref bodies out of the parts list that a bill of materials is made from, and keep bought ones in.
V1: A ref body in the middle of a project appears in no output and still reports a collision.
<!-- file: TC-1.md -->
---
id: TC-1
title: Who appears where
verifies: [C1, C2, C3, C5]
---

GoogleTest.

**Given** a project with one body of each of the seven processes, the cut one with a stock,
**when** the all-bodies STL export, the cut list, the plates and the parts list are made,
**then** they hold: print, cut, laser, cnc and cast; cut only; print only; and all but ref. Exporting the selected ref body alone as STL writes it.
<!-- file: TC-2.md -->
---
id: TC-2
title: A ref body still collides
verifies: [C4]
---

GoogleTest.

**Given** a ref box of 17 × 16 × 15 in and a cut panel that enters it by 1/4 in,
**when** overlaps are checked,
**then** one overlap is reported between the two, 0.25 in deep.
<!-- file: prose.md -->
**Requirement.** A body marked ref is something to design around, such as the mill on its stand. It takes part in overlap checks and measurements, and in nothing else: not in files for the printer or the laser, not in the cut list, the order, the layout or the plans, and not in the bill of materials. Bought parts are not exported either, but they are in the bill of materials. Print plates take only print bodies, and cut lists only cut ones. If a member picks one body by hand and exports just that, they get it, whatever its process.

**Rationale.** TU-2 (SRC-15#p21). Exporting a hand-picked body is assumed: a clear request should not be refused.

**Verification.** GoogleTest on a project with one body of each process.
