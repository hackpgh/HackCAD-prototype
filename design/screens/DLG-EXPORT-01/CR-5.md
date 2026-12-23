---
id: DLG-EXPORT-01.CR-5
target: DLG-EXPORT-01
kind: correction
version: pending
date: 2026-12-23
issue: "#52"
summary: "as built (#52): 3MF is enabled; One file per body and Units are fixed for 3MF; Open with proposes the printer's slicer and decides the 3MF form; the slicer-missing note names the folder; the 3MF notes (S10); Export 3MF on the Print tab; R-XCH-004 C7 (slots over 16), R-XCH-005 C7 (plates out of date); read back without lib3mf"
pins: [definition@0.11.2]
from: b436598c8f5e
to: b9d02d4c5f6b
---

## Clauses

@ E2 edit
~ "Format" choice: "STL", "3MF", "STEP", "DXF", "SVG", "PDF" | the selection | only the formats valid for it; DXF and SVG continue in DLG-EXPORT-02, PDF in DLG-EXPORT-03;[- a format that is not built yet is disabled with "Comes in a later version", today 3MF, and-] PDF is not shown until a sheet can be exported; DXF and SVG are shown but disabled, with a tip that says to select a flat face or to right-click a face or a sketch ▸ Export for cutting, until a flat face is selected; with "STEP" a second choice stands beside it, "AP242" at first or "AP214"
@ E4 edit
~ "One file per body" check box | — | STL and STEP; on at first for STL and off for STEP, whose one file has every part once and each body at its place; off merges everything into one file; remembered for each [-format-]{+format; with 3MF it is off and disabled, its tip saying "A 3MF file has every body once, on its plate; PrusaSlicer gets one file per plate"+}
@ E5 edit
~ "Units" choice "Millimetres" / "Inches" | — | STL only; millimetres at first; with STEP {+and 3MF +}it{+ reads millimetres and+} is disabled, since [-that-]{+those+} [-file-]{+files+} [-is-]{+are+} always in millimetres and [-says-]{+say+} so
@ E8 replace
- "Open with" choice "Bambu Studio", "PrusaSlicer" or "Don't open" | slicers found on this computer | the printer profile's slicer at first; until the slicers are built it is disabled and reads "Comes in a later version"
+ "Open with" choice "Bambu Studio", "PrusaSlicer" or "Don't open" | the slicers HackCAD writes for | the printer profile's slicer at first, "Don't open" when the project has no printer or its printer names no slicer; a 3MF file is written for the slicer chosen here, else for the printer's, else for Bambu Studio; whether the slicer is installed is found out on "Save and open" (S6)
@ E9 edit
~ "Export" and "Save and open" buttons | — | "Save and open" when E8 names a slicer, disabled until [-then;-]{+then with the tip "Choose a slicer under Open with first";+} Cancel stands left of them, and "Export" is the default button
@ S6 replace
- state slicer missing: → "Bambu Studio wasn't found" with "Choose the program…"; the file is saved either way
+ state slicer missing: → "Bambu Studio wasn't found. The files are saved in ‹folder›", or "Bambu Studio didn't start. The files are saved in ‹folder›", with "Choose the program…", which asks for the program, remembers it on this computer and opens the saved files with it; the files are saved either way
@ S10 insert after S9
+ state 3MF notes: 3MF, and the file differs from what the Print tab shows → one line each, such as "Front has no slot of its own, so it is printed from slot 1." when other bodies have slots of their own, "Pin is on no plate, so it is left out. Pack the plates again on the Print tab.", "The plates are out of date, so the bodies lie side by side. Pack them again on the Print tab to use them." and "Shell uses slot 20, but slicers know 16 slots: its faces in slots over 16 keep the body's slot."
@ I1 edit
~ entry: Ctrl/Cmd+E, File ▸ Export, "Export" in command search, or "Export" on any toolbar as the toolbars that have it are [-built-]{+built; "Export 3MF" on the Print tab opens it with 3MF and the bodies marked for printing+}
@ I5 replace
- "Save and open" starts the slicer with all the written files
+ "Save and open" starts the slicer with all the written files once every one is complete, and does not wait for it; the program is the one chosen under S6, else the one installed in the usual place of each system; on macOS an app is started through `open`, so that one that runs already takes the files

## Files

(none)
