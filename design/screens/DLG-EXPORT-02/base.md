---
id: DLG-EXPORT-02
title: Cutting file options
status: active
version: 0.1.0
rev: 0
maturity: draft
area: EXPORT
serves: [F-XCH-4]
satisfies: [F-XCH-4.AC1, F-XCH-4.AC3, F-XCH-4.AC4]
over: SCR-SHELL-02
source: [SRC-16#p19, SRC-15#p52, SRC-15#p23, SRC-23#p17]
hash: 09061803fa44
pins: [definition@0.2.0]
---

E1: "Format" choice "DXF" / "SVG" | — | keeps the other options when changed
E2: "DXF version" choice "2000" / "R12" | — | DXF only; 2000 at first
E3: "Profile" choice, such as "HackPGH laser" or "Plain" | the export profiles | sets layers, colours and line widths
E4: Preview of the outline at scale | the selected face or sketch | cut, score and engrave lines in their colours and line styles; the kerf offset dashed
E5: Operation list: each contour with "Cut", "Score", "Engrave" or "Leave out" | the contours | a click on a contour in the preview selects its row
E6: "Kerf" field | the profile | the cut's width; 0 means no offset
E7: Contour check, such as "6 closed · 0 open" | the outline | green check mark when all are closed
E8: "Export" and "Open with…" buttons | — | —
S1: state open loop: → the gap is drawn in red with its size; E7 turns red; "Join" appears
S2: state small gaps: under 0.01 mm → "Join" closes them without asking
S3: state larger gap: 0.01 mm or more → "Close a 0.4 mm gap with a straight line?" with "Close it" and "Leave it"
S4: state export with open loops: → "1 open line will be exported as it is" must be ticked first
S5: state kerf too wide: the offset makes a contour vanish → "The 2 mm slot is narrower than the cut" and the contour is marked
S6: state not flat: the chosen face is curved → "Pick a flat face or a sketch"
I1: entry: DXF or SVG in DLG-EXPORT-01, or right-click a flat face or sketch ▸ Export for cutting
I2: zoom and pan work in the preview; double-click fits it
A1: every row in E5 can be reached and set from the keyboard
<!-- file: prose.md -->
Where a flat face or sketch becomes a file for the laser or CNC. The check happens before the file is written, because an open outline is usually discovered at the machine.

"Leave out" and the tick in S4 are assumed. The sources say open loops are flagged, not what happens if the member continues.
