---
id: R-XCH-005.CR-1
target: R-XCH-005
kind: correction
version: pending
date: 2026-12-23
issue: "#52"
summary: "as built (#52): 3MF is enabled; One file per body and Units are fixed for 3MF; Open with proposes the printer's slicer and decides the 3MF form; the slicer-missing note names the folder; the 3MF notes (S10); Export 3MF on the Print tab; R-XCH-004 C7 (slots over 16), R-XCH-005 C7 (plates out of date); read back without lib3mf"
from: c2ed9868297f
to: 2df9bc3f0327
---

## Clauses

@ C3 edit
~ A-UI-1 MUST find installed copies of Bambu Studio and PrusaSlicer [-on-]{+where+} each [-system,-]{+system installs them,+} and let the member choose a program by [-hand.-]{+hand, which is remembered on this computer.+}
@ C7 insert after C6
+ A-XCH-1 MUST place the bodies side by side when the plates are out of date, and say that they are.

## Files

```diff
--- a/TC-1.md
+++ b/TC-1.md
@@ -3,3 +3,3 @@
 title: Plates
-verifies: [C1, C2]
+verifies: [C1, C2, C7]
 ---
@@ -9,3 +9,3 @@
 **Given** four 20 mm cubes, two on plate 1 at (50, 50) and (100, 50) and two on plate 2 at the same places; and the same cubes without plates.
-**When** both are exported for each slicer.
-**Then** for Bambu Studio there is one file with two plates of two objects at those positions; for PrusaSlicer two files of two objects; and without plates the four cubes do not overlap.
+**When** both are exported for each slicer; then one cube is made taller and they are exported again.
+**Then** for Bambu Studio there is one file with two plates of two objects at those positions; for PrusaSlicer two files of two objects; without plates the four cubes do not overlap; and after the change there is one file with the cubes side by side and a note that the plates are out of date.
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,2 @@
-**Requirement.** If the project has plates, each body is written at its place and orientation on its plate. Without plates, bodies are placed side by side. Bambu Studio gets all plates in one file. PrusaSlicer works with one bed per file here, so it gets one file per plate, such as `flying-toaster-plate-2.3mf` (assumed, to be confirmed with the current PrusaSlicer). HackCAD looks for both programs, proposes the one that matches the chosen printer, and lets the member choose another. "Save and open" starts it with the finished files. If it is missing or does not start, the file is kept and the message says where.
+**Requirement.** If the project has plates, each body is written at its place and orientation on its plate. Without plates, bodies are placed side by side. Bambu Studio gets all plates in one file. PrusaSlicer works with one bed per file here, so it gets one file per plate, such as `flying-toaster-plate-2.3mf` (assumed, to be confirmed with the current PrusaSlicer). HackCAD looks for both programs where they are usually installed (the Applications folders on macOS, Program Files on Windows, the program path and Flatpak on Linux), proposes the one that matches the chosen printer, and lets the member choose another. When the model changed after the plates were packed, the plates no longer fit it, so the bodies are placed side by side and the export says the plates are out of date. "Save and open" starts it with the finished files. If it is missing or does not start, the file is kept and the message says where.
 
```
