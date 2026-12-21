---
id: DLG-EXPORT-01.CR-3
target: DLG-EXPORT-01
kind: correction
version: 0.16.5
date: 2026-12-21
issue: "#53"
summary: "as built (#53): STEP in and out with AP242 or AP214, one Import step per occurrence, meshes and STEP parts as references with a lock, a move dialog and hiding, files read in a process of their own, and the viewer modules that the kernel's STEP module loads"
pins: [definition@0.11.0]
from: 38f56a8b7262
to: 026475f34c08
---

## Clauses

@ meta.serves
- [F-XCH-1, F-XCH-2 (E8 E9 S6 I5), F-XCH-3 (E2)]
+ [F-XCH-1, F-XCH-2 (E8 E9 S6 I5), F-XCH-3 (E2 S9)]
@ E2 edit
~ "Format" choice: "STL", "3MF", "STEP", "DXF", "SVG", "PDF" | the selection | only the formats valid for it; DXF and SVG continue in DLG-EXPORT-02, PDF in DLG-EXPORT-03; a format that is not built yet is disabled with "Comes in a later version", today [-3MF and STEP,-]{+3MF,+} and DXF, SVG and PDF are not shown until a face, a sketch or a sheet can be [-exported-]{+exported; with "STEP" a second choice stands beside it, "AP242" at first or "AP214"+}
@ E3 edit
~ "Quality" choice "Draft", "Normal", "Fine" | — | STL and 3MF; the tolerance is shown beside it, always in [-millimetres-]{+millimetres; with STEP it is disabled and reads "exact"+}
@ E4 edit
~ "One file per body" check box | — | [-STL;-]{+STL and STEP;+} on at [-first;-]{+first for STL and off for STEP, whose one file has every part once and each body at its place;+} off merges everything into one [-file-]{+file; remembered for each format+}
@ E5 edit
~ "Units" choice "Millimetres" / "Inches" | — | STL only; millimetres at [-first-]{+first; with STEP it is disabled, since that file is always in millimetres and says so+}
@ E6 edit
~ Preview with visible facets, triangle count and file size | the meshes | updates with E1, E3 and E4; the bodies from the front, right and above, each triangle flat with its sides as lines; the size is that of all files [-together-]{+together; for STEP the line reads "12 faces · exact, in millimetres" and the picture shows the bodies as triangles all the same+}
@ S1 edit
~ state nothing to export: no visible body that can be made → "There's nothing to export yet. Reference parts are left out", and "Export" is disabled; with every body unticked it reads "Choose at least one [-body"-]{+body"; when bodies are exported and references are among those chosen, a line still says "Reference parts are left out"+}
@ S9 insert after S8
+ state plain threads: STEP, and a body has threads that are only shown → "2 threads are plain holes in the file"

## Files

(none)
