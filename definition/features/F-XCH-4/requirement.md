---
id: F-XCH-4
title: DXF, SVG and PDF export
status: active
version: 0.12.1
rev: 2
page: FEAT.XCH
slot: features
order: 4
source: [SRC-15#p9, SRC-15#p18, SRC-15#p23, SRC-15#p52, SRC-15#p59, SRC-16#p18, SRC-16#p19, SRC-20#p17, SRC-23#p17]
requires: [F-FEAT-1, F-SKT-2, F-DRW-1]
hash: 08b4eb38e043
pins: [definition@0.10.1]
refs: [UC-1, UC-2]
---

G1: What leaves HackCAD for the laser, the CNC or the printer on paper is exactly the size that was drawn.
C1: A flat face, a sketch or a drawing sheet can be exported as DXF or SVG at true size (EX-1). Must.
C2: Arcs and circles stay true arcs and circles in DXF (EX-1). Must.
C3: Cutting, scoring and engraving are kept apart, so the laser software can tell them from each other (EX-1). Must.
C4: The outline is checked for gaps before export, and the width of the cut can be allowed for. Must.
C5: The layer names and colours HackPGH's laser expects are preset (UF-09). Could.
C6: Drawing sheets export as PDF at true scale, with several pages and embedded fonts (EX-1). Must.
AC1: A 100 mm line measures 100 mm in the exported DXF, SVG and PDF, the last to within 0.1 mm (UC-1).
AC2: A 1:4 Letter sheet with dimensions exports as a PDF that prints at 1:4 (SRC-20#p17, step 15) (UC-2).
AC3: Before a face or sketch is written, the export shows how many contours are closed and how many are open and marks each open one; Join closes gaps up to 1 mm, and a kerf moves cut lines out and holes in by that amount (UC-1).
AC4: The mill stand's acrylic panel exports as one DXF with cuts and engraving on separate layers (SRC-23#p17, step 16) (UC-1).
AC5: Exported dimensions always use the plain drafting style, whatever the member sees on screen (UC-2).
AC6: Each contour is proposed as Cut, Engrave or Leave out, and the choices are remembered for the project (UC-1).
AC7: A DXF can be written as R2000 or R12, with Polylines instead of splines for programs that need them, and an SVG is in mm with one group per operation (UC-1).
AC8: A PDF holds this sheet or all sheets, one page each and as large as the paper, with text that can be searched; a dimension that lost its edge is left out, and the member is told how many were (UC-2).
