---
id: DLG-EXPORT-01
title: Export sheet
status: active
version: 0.1.0
rev: 0
maturity: draft
area: EXPORT
serves: [F-XCH-1, F-XCH-2 (E8 E9 S6 I5), F-XCH-3 (E2)]
satisfies: [F-XCH-1.AC2, F-XCH-1.AC4, F-XCH-2.AC4]
over: SCR-SHELL-02
source: [SRC-16#p3, SRC-16#p18, SRC-15#p38, SRC-15#p52, SRC-19#p24, SRC-24#p24]
hash: 13e590f2cc7a
pins: [definition@0.2.0]
---

E1: "What to export" line, such as "3 bodies · Front, Back, Lid" | the selection | with nothing selected, "Every visible body"; a "Change" link lists bodies with check boxes
E2: "Format" choice: "STL", "3MF", "STEP", "DXF", "SVG", "PDF" | the selection | only the formats valid for it; DXF and SVG continue in DLG-EXPORT-02, PDF in DLG-EXPORT-03
E3: "Quality" choice "Draft", "Normal", "Fine" | — | STL and 3MF; the tolerance is shown beside it
E4: "One file per body" check box | — | STL; on at first; off merges everything into one file
E5: "Units" choice "Millimetres" / "Inches" | — | STL only; millimetres at first
E6: Preview with visible facets, triangle count and file size | the meshes | updates with E1, E3 and E4
E7: "Save to" folder and file names | the project's folder and body names | names can be edited
E8: "Open with" choice "Bambu Studio", "PrusaSlicer" or "Don't open" | slicers found on this computer | the printer profile's slicer at first
E9: "Export" and "Save and open" buttons | — | "Save and open" when E8 names a slicer
S1: state nothing to export: no visible body that can be made → "There's nothing to export yet. Reference parts are left out"
S2: state too large: a body exceeds the printer's bed → amber "Lid is 262 mm long; the Prusa MK4 bed is 250 mm" with "Split for printing"
S3: state not closed: a body's mesh is open → red "Front isn't a closed solid" with "Show me"; that body is not exported
S4: state working: → a progress bar per file with "Cancel"
S5: state file exists: → "Replace 3 files?" with "Replace", "Keep both" and "Cancel"
S6: state slicer missing: → "Bambu Studio wasn't found" with "Choose the program…"; the file is saved either way
S7: state cannot write: → "Can't save to ‹folder›: ‹reason›" with "Choose another folder"; no partial file is left
S8: state done: → "3 files saved" with "Show in folder"
I1: entry: Ctrl/Cmd+E, File ▸ Export, or "Export" on any toolbar
I2: the arrow beside "Export" lists other outputs, such as "Batch…", "By process…" and "Bill of materials…"; each opens its own dialog
I3: the last format, quality and folder are remembered for the project
I4: "Show me" closes the sheet and frames the open edges in red with a warning triangle
I5: "Save and open" starts the slicer with all the written files
A1: the triangle count and file size are announced when they change; Enter exports, Esc cancels
<!-- file: prose.md -->
One sheet for every export, opened the same way from every workspace. It offers only what makes sense for the selection and shows the result before writing it. Problems that would ruin a print are shown here rather than in the slicer.

The batch, by-process and bill-of-materials dialogs belong to the parameter, fabrication and assembly designs.
