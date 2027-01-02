---
id: R-FEAT-027
title: Put a drawing on a face at an exact size
status: active
version: pending
rev: 5
page: REQ.FEAT
slot: reqs
order: 27
requires: [R-FEAT-009]
source: [F-FEAT-11.AC3, F-FEAT-11.AC5, F-FEAT-11.C1]
constrained_by: [A-XCH-1, A-EVAL-1, A-UI-1, A-FILE-1]
design: [SCR-MODEL-14.E1, SCR-MODEL-14.E3, SCR-MODEL-14.E5, SCR-MODEL-14.E9, SCR-MODEL-14.S1, SCR-MODEL-14.S2, SCR-MODEL-14.S4]
hash: 79ec4aca6b1f
pins: [specification@0.21.3]
refs: [A-EVAL-1, A-FILE-1, A-UI-1, A-XCH-1]
---

C1: A-XCH-1 MUST read lines, arcs, circles, ellipses, splines and Bézier paths from SVG and DXF files as exact curves, splines above the third degree as eight cubic curves for each span, and filled SVG shapes as closed outlines.
C2: A-XCH-1 MUST take the size from the file's units, and 96 units per inch for an SVG without units.
C3: A-EVAL-1 MUST scale the drawing evenly to the typed width and centre its bounding box on the face until the member moves or turns it.
C4: A-XCH-1 MUST report the number of closed and open outlines and the two ends of each open one.
C5: A-EVAL-1 MUST close gaps of up to 0.01 mm on request, and leave open outlines out of raised or sunk shapes.
C6: A-FILE-1 MUST store the drawing in the project, so that the original file is not needed again.
C7: A-XCH-1 MUST refuse a file without outlines and one over 50 MB or 100,000 curves, with the reason, and MUST ignore scripts and links in SVG files.
C8: A-UI-1 MUST say under the drawing's width how many texts of the file were left out, and that the file names no unit when it does not.
C9: A-XCH-1 MUST refuse a drawing in which any number of a curve is not finite or is 1,000,000 mm or more, with the reason.
C10: A-XCH-1 MUST refuse an SVG file whose style sheets, attributes and repeated parts together need more than 200,000,000 letters of work, with the reason; a rule counts each time it is looked for or used, and the limit is HackCAD's own, from measurements (#381).
C11: A-XCH-1 MUST name what else a file has and is not read as it is drawn, by kind and count, without refusing a drawing that has outlines, also what a DXF file hides and a style sheet in another file; A-UI-1 MUST show it under the drawing's width.
V1: A drawing with known sizes is placed and measured.
