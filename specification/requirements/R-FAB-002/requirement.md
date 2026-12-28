---
id: R-FAB-002
title: Reference bodies stay out of everything that is made
status: active
version: pending
rev: 4
page: REQ.FAB
slot: reqs
order: 2
source: [F-FAB-1.C2, F-FAB-1.AC3]
constrained_by: [A-XCH-1, A-WOOD-1, A-PRT-1, A-KERN-1, A-DOC-1, M-BODY-1]
design: [SCR-WOOD-09.S1]
requires: [R-FAB-001]
hash: b91d13db137d
pins: [specification@0.21.1]
refs: [A-DOC-1, A-KERN-1, A-PRT-1, A-WOOD-1, A-XCH-1]
---

C1: A-XCH-1 MUST leave ref and bought bodies out of every STL, 3MF, STEP, DXF, SVG and by-process export, unless the member selected that body by hand for a single-body export.
C2: A-WOOD-1 MUST leave every body that is not cut out of the cut list, the lumber order, the sheet layout and the plans' part pages.
C3: A-PRT-1 MUST leave every body that is not print off the plates, out of the bed check and out of the filament estimate.
C4: A-KERN-1 MUST include ref bodies in overlap checks and distance measurements.
C5: A-DOC-1 MUST leave ref bodies out of the parts list that a bill of materials is made from, and keep bought ones in.
V1: A ref body in the middle of a project appears in no output and still reports a collision.
