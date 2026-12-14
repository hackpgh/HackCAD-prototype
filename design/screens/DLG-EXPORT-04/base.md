---
id: DLG-EXPORT-04
title: Import
status: active
version: 0.1.0
rev: 0
maturity: draft
area: EXPORT
serves: [F-XCH-3]
satisfies: [F-XCH-3.AC2, F-XCH-3.AC4, F-XCH-3.AC5]
over: SCR-SHELL-02
source: [SRC-15#p18, SRC-15#p52, SRC-16#p9]
hash: adf4224fb1cc
pins: [definition@0.2.0]
---

E1: File name and kind, such as "bracket.step · 1 part" | the file | with the size it will have, such as "80 × 40 × 12 mm"
E2: "Bring in as": "Part" or "Reference" | the kind of file | STEP can be either; meshes are always "Reference", with the reason beside it
E3: "The file's units" choice | the file | only for a mesh with no units; "Millimetres" at first; E1's size updates
E4: Preview | the file | beside a 100 mm scale bar
E5: "Import" and "Cancel" buttons | — | —
S1: state reading: → a progress bar with "Cancel"
S2: state unreadable: → "Can't read ‹file›: ‹reason›"; nothing is added
S3: state partly read: some faces could not be read → "2 of 140 faces couldn't be read" with "Import anyway" and "Cancel"
S4: state suspicious size: smaller than 1 mm or larger than 10 m → amber "That's very small. Are the units right?"
S5: state imported: → a Part joins the tree as one "Import" step; a Reference is grey, see-through and has a lock icon
I1: entry: File ▸ Import, or dropping a .step, .stp, .stl, .obj or .3mf file on the viewport
I2: Import can be undone in one step
A1: the size line is announced when the units change
<!-- file: prose.md -->
The size in the first line catches the most common import mistake, wrong units, before the part is in the project. DXF and SVG import is part of sketching and decoration and has its own design.
