---
id: DLG-EXPORT-02
title: Cutting file options
status: active
version: 0.16.12
rev: 2
maturity: draft
area: EXPORT
serves: [F-XCH-4]
satisfies: [F-XCH-4.AC1, F-XCH-4.AC3, F-XCH-4.AC4]
over: SCR-SHELL-02
source: [SRC-16#p19, SRC-15#p52, SRC-15#p23, SRC-23#p17]
hash: 83e922739d29
pins: [definition@0.11.2, design@0.16.15]
refs: [DLG-EXPORT-01]
---

E1: "Format" choice "DXF" / "SVG" | — | keeps the other options when changed; the format chosen in DLG-EXPORT-01, else the last one of the project, else the profile's
E2: "DXF version" choice "2000" / "R12", and "Polylines" | — | DXF only, disabled for SVG; 2000 at first; "Polylines" writes splines and ellipses as short straight lines within 0.01 mm, as R12 always does
E3: "Profile" choice, such as "HackPGH laser" or "Plain" | the export profiles | sets layers, colours and line widths
E4: Preview of the outline at scale | the selected face or sketch | cut, score and engrave lines in their colours and line styles; the kerf offset dashed
E5: Operation list: each contour with a sample of its line, its name and "Cut", "Score", "Engrave" or "Leave out" | the contours, named Outline, Hole 1, Line 1 or Engraving 1 in the order they are found | a click on a contour in the preview selects its row; outlines, holes and lines with a gap are proposed "Cut", other lines and engraved recesses "Engrave"
E6: "Kerf" field, in mm from 0 to 5, with a sample of the dashed kerf line | the profile | the cut's width; 0 means no offset
E7: Contour check, such as "6 closed · 0 open" | the outline | in green with a green check mark before it when all are closed; left-out contours are not counted
E8: "Export" and "Open with…" buttons, beside Cancel | — | "Export" asks where to save, writes the file and closes the dialog; it is disabled, with the reason as its tip, while a contour is too narrow or open lines are not ticked; "Open with…" is disabled, its tip saying it comes in a later version
S1: state open loop: open ends at most 1 mm apart → the gap is drawn in red with its size; E7 turns red; "Join" appears; ends further apart are a line drawn so on purpose
S2: state small gaps: under 0.01 mm → "Join" closes them without asking
S3: state larger gap: 0.01 mm or more → "Close a 0.4 mm gap with a straight line?" with "Close it" and "Leave it"
S4: state export with open loops: → "1 open line will be exported as it is" must be ticked first
S5: state kerf too wide: the offset makes a contour vanish or cross itself → "‹contour›: the 2 mm slot is narrower than the cut." below the list, and the contour is drawn in red; contours that lie on each other or cross are named there too, without stopping the export
S6: state not flat: the chosen face is curved → "Pick a flat face or a sketch"; a missing sketch or a failed step is named the same way; the preview stays empty and "Export" is disabled
I1: entry: DXF or SVG in DLG-EXPORT-01 with a flat face selected, or right-click a face in the view or a sketch in the model tree ▸ "Export for cutting…"
I2: zoom and pan work in the preview; double-click fits it
I3: the choices (profile, format, version, polylines, kerf, folder and each contour's operation) are remembered for the project on this computer
A1: every row in E5 can be reached and set from the keyboard
