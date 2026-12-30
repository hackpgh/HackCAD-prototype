---
id: SCR-MODEL-14
title: Text, artwork and scales
status: active
version: 0.17.4
rev: 2
area: MODEL
maturity: draft
serves: [F-FEAT-11]
satisfies: [F-FEAT-11.AC1, F-FEAT-11.AC2, F-FEAT-11.AC3, F-FEAT-11.AC4, F-FEAT-11.AC5]
source: [SRC-15#p25, SRC-18#p25, SRC-20#p12, SRC-23#p12, SRC-24#p22, SRC-26#p15]
hash: 6525a25efda4
pins: [definition@0.12.4, design@0.17.4]
---

E1: Source | Text, a drawing file, a sketch, or a scale | a list; a file can also be dropped on a face.
E2: Text, Font, Height | fields | Text only.
E3: Width | value; the height follows | drawing files only; starts at the size stored in the file; for a file without units the panel asks to check it.
E4: Result | "Emboss (raise)" or "Engrave (sink)" | with Height or Depth; Text begins raised, Engrave begins sunk.
E5: Position | two numbers, right and up from the middle of the face, or dragged; angle | snaps to the middle of the face; a button puts it back there; from the zero point for a scale that has one.
E6: Scale | Length, Tick every, Number every, Zero point, Direction | scales only; Zero point is a round edge that was clicked, or the middle of the face.
E7: Fence scale | preset | two rules front to back, one at each end of the fence, zero at the clicked bit opening, readable from the front.
E8: Left-right rule | tick box, off by default | Fence scale only.
E9: File report | after a drop | "14 closed outlines · 2 open", with Show for the loose ends and the tick box "Close gaps under 0.01 mm"; texts in the file are left out and counted.
E10: Rules apart | the distance between the two rules | Fence scale only; at first as far as the face allows, 24 in at most.
E11: Through | tick box, off by default | engraving only; without it a depth that goes through the part is refused.
E12: Thinnest line | the width of the bit or line that the member will use | empty means the nozzle of the chosen printer.
S1: empty: "Type text, or drop an SVG or DXF file on a face".
S2: file cannot be read: the name of the file and the reason, such as "This file has no outlines, only text. Turn the text into paths in the program that made it."
S3: lettering too fine for the printer or bit: amber, "The thinnest line is 0.321 mm: lines thinner than 0.4 mm may not print."; only when a printer is chosen; with a width in E12 it ends "are too thin for this bit." instead.
S4: runs over the edge: amber outline, "Runs over the edge of the face."; OK stays on.
S5: missing font or character: "This computer doesn't have Futura. If you change the words, Inter Bold is used instead."; the outlines stay as they are until then; a character the font lacks is named and comes from the built-in font.
I1: entry: Text on the toolbar of Woodworking and 3D print, Engrave on that of Woodworking, or dropping a file on a face.
I2: a double-click on the step reopens the text for editing.
A1: the text of the lettering is part of the step's name ("Text · TOAST").
