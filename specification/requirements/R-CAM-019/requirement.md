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
pins: [specification@0.20.9]
---

C1: A-XCH-1 MUST write one DXF or SVG file per setup, with the outlines as that side is seen from above and the setup's zero as the origin.
C2: A-XCH-1 MUST put outlines of different operations or depths on different layers named operation-depth-unit, such as POCKET-9.525MM, and through cuts on OUTLINE-THROUGH.
C3: A-XCH-1 MUST write finished outlines, not toolpaths, and the pin holes on a layer of their own named PINS.
C4: A-XCH-1 MUST refuse to write an outline that is open by more than 0.001 mm.
C5: A-XCH-1 MUST name the operation.
V1: Both files of the router table, opened in another program, line up on the pin holes.
