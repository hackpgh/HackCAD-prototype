---
id: R-XCH-010
title: Write DXF files
status: active
version: 0.20.18
rev: 2
page: REQ.XCH
slot: reqs
order: 10
source: [F-XCH-4.AC1, F-XCH-4.C1, F-XCH-4.C2, F-XCH-4.C3, SRC-15#p52, F-XCH-4.AC7]
constrained_by: [A-XCH-1]
design: [DLG-EXPORT-02.E2, UC-EXPORT-02]
hash: 9916624dec1d
pins: [specification@0.21.1]
refs: [A-XCH-1]
---

C1: A-XCH-1 MUST write ASCII DXF in the 2000 form (AC1015) by default and R12 (AC1009) when chosen, from a flat face, a sketch or a drawing sheet.
C2: A-XCH-1 MUST write coordinates in millimetres at true size, and `$INSUNITS` 4 (millimetres) in the header.
C3: A-XCH-1 MUST write lines, arcs and circles as LINE, ARC and CIRCLE.
C4: A-XCH-1 MUST write splines and ellipses as SPLINE and ELLIPSE in the 2000 form, or as polylines within 0.01 mm when chosen and always in R12.
C5: A-XCH-1 MUST put each operation on its own layer with the name and colour from the export profile.
C6: A-XCH-1 MUST place a face flat in the XY plane as seen from outside, with its lower left corner at the origin.
C7: A-XCH-1 MUST leave construction lines, references and constraints out.
V1: An independent DXF reader opens the file without an error and has the expected size.
