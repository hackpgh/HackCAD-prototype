---
id: DLG-EXPORT-01
title: Export sheet
status: active
version: pending
rev: 10
maturity: draft
area: EXPORT
serves: [F-XCH-1, F-XCH-2 (E8 E9 S6 I5), F-XCH-3 (E2 S9)]
satisfies: [F-XCH-1.AC2, F-XCH-1.AC4, F-XCH-2.AC4]
over: SCR-SHELL-02
source: [SRC-16#p3, SRC-16#p18, SRC-15#p38, SRC-15#p52, SRC-19#p24, SRC-24#p24]
hash: f99984a0a955
pins: [definition@0.12.3]
refs: [DLG-EXPORT-02, DLG-EXPORT-03, SCR-WOOD-09]
---

E1: "What to export" line, such as "3 bodies · Front, Back, Lid" | the selection | with nothing selected, "Every visible body"; the "Change" button at the right folds out a list of the visible and selected bodies with check boxes under the line; a long line of names is shortened, with all of them in its tooltip
E2: "Format" choice: "STL", "3MF", "STEP", "DXF", "SVG", "PDF" | the selection | only the formats valid for it; DXF and SVG continue in DLG-EXPORT-02, PDF in DLG-EXPORT-03, which is always enabled and offers a new drawing when there is none; DXF and SVG are shown but disabled, with a tip that says to select a flat face or one sketch or to right-click it ▸ Export for cutting, until a flat face, or one sketch and nothing else, is selected; as with a face, the other formats are then for every visible body; with "STEP" a second choice stands beside it, "AP242" at first or "AP214"
E3: "Quality" choice "Draft", "Normal", "Fine" | — | STL and 3MF; the tolerance is shown beside it, always in millimetres; with STEP it is disabled and reads "exact"
E4: "One file per body" check box | — | STL and STEP; on at first for STL and off for STEP, whose one file has every part once and each body at its place; off merges everything into one file; remembered for each format; with 3MF it is off and disabled, its tip saying "A 3MF file has every body once, on its plate; PrusaSlicer gets one file per plate"
E5: "Units" choice "Millimetres" / "Inches" | — | STL only; millimetres at first; with STEP and 3MF it reads millimetres and is disabled, since those files are always in millimetres and say so
E6: Preview with visible facets, triangle count and file size | the meshes | updates with E1, E3 and E4; the bodies from the front, right and above, each triangle flat with its sides as lines; the size is that of all files together; for STEP the line reads "12 faces · exact, in millimetres" and the picture shows the bodies as triangles all the same
E7: "Save to" folder and file names | the project's folder and body names | names can be edited and keep what was typed; the folder has a "…" button; one row per file, or one for the merged file
E8: "Open with" choice "Bambu Studio", "PrusaSlicer" or "Don't open" | the slicers HackCAD writes for | the printer profile's slicer at first, "Don't open" when the project has no printer or its printer names no slicer; a 3MF file is written for the slicer chosen here, else for the printer's, else for Bambu Studio; whether the slicer is installed is found out on "Save and open" (S6)
E9: "Export" and "Save and open" buttons | — | "Save and open" when E8 names a slicer, disabled until then with the tip "Choose a slicer under Open with first"; Cancel stands left of them, and "Export" is the default button
S1: state nothing to export: no visible body that is made: a reference and a bought body are offered only when that one body alone was picked → "There's nothing to export yet. Reference parts are left out", and "Export" is disabled; with every body unticked it reads "Choose at least one body"; with a face or a sketch selected and no such body it reads "There's no body to export. DXF and SVG save the lines of what you selected"; when bodies are exported and references are among those chosen, a line still says "Reference parts are left out"
S2: state too large: a body exceeds the printer's bed → amber "Lid is 262 mm long; the Prusa MK4 bed is 250 mm" with "Split for printing", which closes the dialog and starts the Split tool on that body; at most four bodies are named, then "2 more are larger than the bed"
S3: state not closed: a body's mesh is open → red "Front isn't a closed solid. It is left out" with "Show me"; that body is not exported, nor one whose step failed: "Front is left out: ‹reason›"
S4: state working: → a progress bar per file with "Cancel", which stops the export and keeps the dialog open: "Cancelled. No file was written"
S5: state file exists: → "Replace 3 files?", or "Replace ‹name›?" for one, with "Replace", "Keep both" and "Cancel"; "Keep both" gives the new files the next free number, such as `-2`
S6: state slicer missing: → "Bambu Studio wasn't found. The files are saved in ‹folder›", or "Bambu Studio didn't start. The files are saved in ‹folder›", with "Choose the program…", which asks for the program, remembers it on this computer and opens the saved files with it; the files are saved either way
S7: state cannot write: → "Can't save to ‹folder›: ‹reason›" with "Choose another folder"; no partial file is left; without a folder it reads "Choose the folder for the files" with "Choose a folder"
S8: state done: → "3 files saved", or "‹name› saved" for one, with "Show in folder"; the dialog stays open and "Cancel" becomes "Close"
S9: state plain threads: STEP, and a body has threads that are only shown → "2 threads are plain holes in the file"
S10: state 3MF notes: 3MF, and the file differs from what the Print tab shows → one line each, such as "Front has no slot of its own, so it is printed from slot 1." when other bodies have slots of their own, "Pin is on no plate, so it is left out. Pack the plates again on the Print tab.", "The plates are out of date, so the 4 bodies lie side by side. Pack them again on the Print tab to use them." and "Shell uses slot 20, but slicers know 16 slots: its faces in slots over 16 keep the body's slot."; a note that names several bodies counts them first, such as "These 2 bodies are on no plate, so they are left out: Pin and Wing. Pack the plates again on the Print tab."
I1: entry: Ctrl/Cmd+E, File ▸ Export (both open DLG-EXPORT-03 instead while Drawing is open), "Export" in command search, or "Export" on any toolbar as the toolbars that have it are built; "Export 3MF" on the Print tab opens it with 3MF and the bodies marked for printing
I2: the arrow beside "Export" lists other outputs, such as "Batch…", "By process…" and "Bill of materials…"; each opens its own dialog; the arrow is left out until the first of them is built; Batch export is reached from the File menu, the search and the Variants tab instead, and the export by process (SCR-WOOD-09.E4) from the File menu and the search
I3: the last format, quality and folder are remembered for the project on this computer; the folder only while it exists
I4: "Show me" closes the sheet and frames the open edges in red with a warning triangle; they stay over everything, with a hint line, until Esc or a change of the bodies
I5: "Save and open" starts the slicer with all the written files once every one is complete, and does not wait for it; the program is the one chosen under S6, else the one installed in the usual place of each system; on macOS an app is started through `open`, so that one that runs already takes the files
A1: the triangle count and file size are announced when they change; Enter exports, Esc cancels
