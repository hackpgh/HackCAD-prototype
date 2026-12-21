---
id: DLG-EXPORT-04
title: Import
status: active
version: 0.16.6
rev: 3
maturity: draft
area: EXPORT
serves: [F-XCH-3]
satisfies: [F-XCH-3.AC2, F-XCH-3.AC4, F-XCH-3.AC5]
over: SCR-SHELL-02
source: [SRC-15#p18, SRC-15#p52, SRC-16#p9]
hash: 49a9679f8d75
pins: [definition@0.11.1, design@0.16.6]
---

E1: File name and kind, such as "bracket.step · 1 part" | the file | with the size it will have, such as "80 × 40 × 12 mm", in the project's units; "2 parts, 5 bodies" when a part comes more than once, "1 mesh" for a mesh
E2: "Bring in as": "Part" or "Reference" | the kind of file | STEP can be either; "Part" at first; a tooltip on each says what it is for; meshes are always "Reference", with the reason below it: "A mesh has no exact faces to change"
E3: "The file's units" choice | the file | only for a mesh with no units, STL and OBJ; "Millimetres" at first, or "Inches"; E1's size and E4 update
E4: Preview | the file | the bodies from the front, right and above, beside a 100 mm scale bar in the same scale; the bar takes at most four fifths of the width, so a small part is drawn small
E5: "Import" and "Cancel" buttons | — | at the right; "Import" is the default button, disabled until the file is read
S1: state reading: → "Reading the file…" with a progress bar beside it, and "Cancel", which stops the reading at once
S2: state unreadable: → "Can't read ‹file›: ‹reason›"; nothing is added, and "Cancel" becomes "Close"
S3: state partly read: some faces could not be read → "2 of 140 faces couldn't be read" with "Import anyway" in place of "Import"; a body that is not closed, for that or another reason, is named with "1 body is not closed and comes in as a surface"
S4: state suspicious size: smaller than 1 mm or larger than 10 m → amber "That's very small. Are the units right?" or "That's very large. Are the units right?"
S5: state imported: → a Part joins the tree as one "Import" step; a Reference is grey, see-through and has a lock icon; an assembly gives one part per product, with one "Import" step for each place it has
I1: entry: File ▸ Import, or dropping a .step, .stp, .stl, .obj or .3mf file on the viewport; several dropped files are asked about one after the other, and a drop never takes the file away
I2: Import can be undone in one step, however many parts it brought
A1: the size line is announced when the units change
