---
id: R-XCH-011
title: Write SVG files
status: active
version: 0.20.18
rev: 2
page: REQ.XCH
slot: reqs
order: 11
source: [F-XCH-4.AC1, F-XCH-4.C1, F-XCH-4.C3, SRC-15#p52, SRC-16#p19, F-XCH-4.AC7]
constrained_by: [A-XCH-1]
design: [DLG-EXPORT-02.E1, DLG-EXPORT-02.E4]
hash: 88c0a928c4a8
pins: [specification@0.21.1]
refs: [A-XCH-1]
---

C1: A-XCH-1 MUST write SVG 1.1 with `width` and `height` in mm on the root element and a `viewBox` in which one unit is one millimetre.
C2: A-XCH-1 MUST write arcs and circles as arcs and circles, and other curves as cubic curves within 0.01 mm.
C3: A-XCH-1 MUST give each contour the stroke colour of its operation (cut, score or engrave) from the export profile, and put each operation in a group with its name as the ID.
C4: A-XCH-1 MUST write cut and score lines with no fill and the hairline width of the profile, and engraved areas filled.
C5: A-XCH-1 MUST write each closed contour as one closed path.
C6: A-XCH-1 MUST use a margin of 0 around the drawing and no text that depends on an installed font.
V1: A standard SVG parser measures the same size as the model.
