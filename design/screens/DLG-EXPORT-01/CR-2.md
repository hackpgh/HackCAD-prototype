---
id: DLG-EXPORT-01.CR-2
target: DLG-EXPORT-01
kind: correction
version: 0.16.4
date: 2026-12-21
issue: "#51"
summary: "as built (#51): STL export with preview and body checks; 3MF, STEP, sketch and sheet formats and opening in a slicer follow with their own issues"
pins: [definition@0.11.0]
from: 28cc24ef89c9
to: 38f56a8b7262
---

## Clauses

@ E1 edit
~ "What to export" line, such as "3 bodies · Front, Back, Lid" | the selection | with nothing selected, "Every visible body"; [-a-]{+the+} "Change" [-link-]{+button+} [-lists-]{+at the right folds out a list of the visible and selected+} bodies with check boxes{+ under the line; a long line of names is shortened, with all of them in its tooltip+}
@ E2 edit
~ "Format" choice: "STL", "3MF", "STEP", "DXF", "SVG", "PDF" | the selection | only the formats valid for it; DXF and SVG continue in DLG-EXPORT-02, PDF in [-DLG-EXPORT-03-]{+DLG-EXPORT-03; a format that is not built yet is disabled with "Comes in a later version", today 3MF and STEP, and DXF, SVG and PDF are not shown until a face, a sketch or a sheet can be exported+}
@ E3 edit
~ "Quality" choice "Draft", "Normal", "Fine" | — | STL and 3MF; the tolerance is shown beside [-it-]{+it, always in millimetres+}
@ E6 edit
~ Preview with visible facets, triangle count and file size | the meshes | updates with E1, E3 and [-E4-]{+E4; the bodies from the front, right and above, each triangle flat with its sides as lines; the size is that of all files together+}
@ E7 edit
~ "Save to" folder and file names | the project's folder and body names | names can be edited{+ and keep what was typed; the folder has a "…" button; one row per file, or one for the merged file+}
@ E8 edit
~ "Open with" choice "Bambu Studio", "PrusaSlicer" or "Don't open" | slicers found on this computer | the printer profile's slicer at [-first-]{+first; until the slicers are built it is disabled and reads "Comes in a later version"+}
@ E9 edit
~ "Export" and "Save and open" buttons | — | "Save and open" when E8 names a [-slicer-]{+slicer, disabled until then; Cancel stands left of them, and "Export" is the default button+}
@ S1 edit
~ state nothing to export: no visible body that can be made → "There's nothing to export yet. Reference parts are left [-out"-]{+out", and "Export" is disabled; with every body unticked it reads "Choose at least one body"+}
@ S2 edit
~ state too large: a body exceeds the printer's bed → amber "Lid is 262 mm long; the Prusa MK4 bed is 250 mm" with "Split for [-printing"-]{+printing", which closes the dialog and starts the Split tool on that body; at most four bodies are named, then "2 more are larger than the bed"+}
@ S3 edit
~ state not closed: a body's mesh is open → red "Front isn't a closed [-solid"-]{+solid. It is left out"+} with "Show me"; that body is not [-exported-]{+exported, nor one whose step failed: "Front is left out: ‹reason›"+}
@ S4 edit
~ state working: → a progress bar per file with [-"Cancel"-]{+"Cancel", which stops the export and keeps the dialog open: "Cancelled. No file was written"+}
@ S5 edit
~ state file exists: → "Replace 3 [-files?"-]{+files?", or "Replace ‹name›?" for one,+} with "Replace", "Keep both" and [-"Cancel"-]{+"Cancel"; "Keep both" gives the new files the next free number, such as `-2`+}
@ S7 edit
~ state cannot write: → "Can't save to ‹folder›: ‹reason›" with "Choose another folder"; no partial file is [-left-]{+left; without a folder it reads "Choose the folder for the files" with "Choose a folder"+}
@ S8 edit
~ state done: → "3 files {+saved", or "‹name› +}saved"{+ for one,+} with "Show in [-folder"-]{+folder"; the dialog stays open and "Cancel" becomes "Close"+}
@ I1 edit
~ entry: Ctrl/Cmd+E, File ▸ Export, {+"Export" in command search, +}or "Export" on any toolbar{+ as the toolbars that have it are built+}
@ I2 edit
~ the arrow beside "Export" lists other outputs, such as "Batch…", "By process…" and "Bill of materials…"; each opens its own [-dialog-]{+dialog; the arrow is left out until the first of them is built+}
@ I3 edit
~ the last format, quality and folder are remembered for the project{+ on this computer; the folder only while it exists+}
@ I4 edit
~ "Show me" closes the sheet and frames the open edges in red with a warning [-triangle-]{+triangle; they stay over everything, with a hint line, until Esc or a change of the bodies+}

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -7,3 +7,3 @@
   HStack(spacing: 8) {
-    HStack(spacing: 10) { Text("3 bodies · Front, Back, Lid").bold(); Link("Change", destination: "#") }.id("E1"); Callout(1)
+    HStack(spacing: 10) { Text("3 bodies · Front, Back, Lid").bold(); Spacer(); PushButton("Change") }.id("E1"); Callout(1)
   }
@@ -18,5 +18,5 @@
           HStack(spacing: 5) { LineEdit("Documents/HackCAD/retro handheld").frame(width: 226); PushButton("…") }
-          LineEdit("Front.stl").frame(width: 226)
-          LineEdit("Back.stl").frame(width: 226)
-          LineEdit("Lid.stl").frame(width: 226)
+          LineEdit("retro handheld-Front.stl").frame(width: 226)
+          LineEdit("retro handheld-Back.stl").frame(width: 226)
+          LineEdit("retro handheld-Lid.stl").frame(width: 226)
         }
```
