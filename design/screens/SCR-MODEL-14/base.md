---
id: SCR-MODEL-14
title: Text, artwork and scales
status: active
version: 0.1.0
rev: 0
area: MODEL
maturity: draft
serves: [F-FEAT-11]
satisfies: [F-FEAT-11.AC1, F-FEAT-11.AC2, F-FEAT-11.AC3, F-FEAT-11.AC4, F-FEAT-11.AC5]
source: [SRC-15#p25, SRC-18#p25, SRC-20#p12, SRC-23#p12, SRC-24#p22, SRC-26#p15]
hash: 3cc9fd397411
pins: [definition@0.2.0]
---

E1: Source | Text, a drawing file, a sketch, or a scale | a file can be dropped on a face.
E2: Text, Font, Height | fields | Text only.
E3: Width | value; the height follows | drawing files only; starts at the size stored in the file.
E4: Result | Emboss (raise) or Engrave (sink) | with Height or Depth.
E5: Position | centred on the face, or dragged; angle | snaps to the middle of the face.
E6: Scale | Length, Tick every, Number every, Zero point, Direction | scales only.
E7: Fence scale | preset | two rules front to back, one at each end of the fence, zero at the clicked bit opening, readable from the front.
E8: Left-right rule | tick box, off by default | Fence scale only.
E9: File report | after a drop | "14 closed outlines · 2 open", with Show and "Close gaps under 0.01 mm".
S1: empty: "Type text, or drop an SVG or DXF file on a face".
S2: file cannot be read: "This file has no outlines HackCAD can use", with the reason.
S3: lettering too fine for the printer or bit: amber, "Lines thinner than 0.4 mm may not print".
S4: runs over the edge: amber outline, "Runs over the edge of the face".
I1: entry: Text or Engrave on the toolbar, or dropping a file.
I2: a double-click on the step reopens the text for editing.
A1: the text of the lettering is part of the step's name ("Text · TOAST").
<!-- file: prose.md -->
One tool puts lettering, drawings and rulers on a face. The fence scale is ready-made, because members set the direction wrong when they built it themselves.
