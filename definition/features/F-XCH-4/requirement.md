---
id: F-XCH-4
title: DXF, SVG and PDF export
status: active
version: 0.2.0
rev: 0
page: FEAT.XCH
slot: features
order: 4
source: [SRC-15#p9, SRC-15#p18, SRC-15#p23, SRC-15#p52, SRC-15#p59, SRC-16#p18, SRC-16#p19, SRC-20#p17, SRC-23#p17]
requires: [F-FEAT-1, F-SKT-2]
hash: 13d8f55f00d5
pins: [definition@0.10.1]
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
AC3: An outline with a gap is shown with the gap before the file is written (UC-1).
AC4: The mill stand's acrylic panel exports as one DXF with cuts and engraving on separate layers (SRC-23#p17, step 16) (UC-1).
AC5: Exported dimensions always use the plain drafting style, whatever the member sees on screen (UC-2).
