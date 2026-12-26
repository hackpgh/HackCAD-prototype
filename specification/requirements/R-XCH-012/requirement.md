---
id: R-XCH-012
title: Check outlines and allow for the cut
status: active
version: 0.20.18
rev: 2
page: REQ.XCH
slot: reqs
order: 12
source: [F-XCH-4.AC3, F-XCH-4.C4, SRC-15#p52, SRC-16#p19]
constrained_by: [A-XCH-1, A-UI-1]
design: [DLG-EXPORT-02.E6, DLG-EXPORT-02.E7, DLG-EXPORT-02.S1, DLG-EXPORT-02.S2, DLG-EXPORT-02.S3, DLG-EXPORT-02.S4, DLG-EXPORT-02.S5, FL-EXPORT-02]
requires: [R-XCH-010, R-XCH-011]
hash: 5000c3089739
pins: [specification@0.21.1]
refs: [A-DOC-1, A-UI-1, A-XCH-1]
---

C1: A-XCH-1 MUST join ends that are at most 0.001 mm apart into one contour, without a message, before every DXF and SVG export.
C2: A-XCH-1 MUST report the number of closed and open contours, and the position and size of each gap, before writing.
C3: A-UI-1 MUST offer "Join", which closes gaps under 0.01 mm at once and asks about each larger one, up to a distance of 1 mm; ends further apart are taken as the ends of a line drawn so on purpose and are not reported as a gap.
C4: A-UI-1 MUST export open contours only after the member has confirmed it.
C5: A-XCH-1 MUST move cut contours by half the kerf: outlines outward and holes inward; score and engrave lines MUST NOT move.
C6: A-XCH-1 MUST report a contour that vanishes or crosses itself because of the kerf, and not export until it is changed or left out.
C7: A-XCH-1 MUST report contours that cross or lie on top of each other.
C8: A-DOC-1 MUST NOT change the model because of "Join" or the kerf.
V1: The exported hole for a 6 mm pin with a 0.2 mm kerf measures 5.8 mm.
