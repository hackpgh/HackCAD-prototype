---
id: R-FAB-003.CR-1
target: R-FAB-003
kind: revision
version: pending
date: 2026-12-26
issue: "#74"
summary: "as built (#74): the process of every body with its chip, menu and filter, which bodies count in which output, and the export by process"
from: 96138dee43f1
to: 32d22b9f003d
---

## Clauses

@ meta.design
- [SCR-WOOD-09.E4, SCR-WOOD-09.S3, SCR-WOOD-09.I3]
+ [SCR-WOOD-09.E4, SCR-WOOD-09.E5, SCR-WOOD-09.S3, SCR-WOOD-09.S5, SCR-WOOD-09.S6, SCR-WOOD-09.S7, SCR-WOOD-09.S8, SCR-WOOD-09.I3, SCR-WOOD-09.I4]
@ C2 edit
~ A-XCH-1 MUST write each group into its own folder, named after the process, {+cut, laser, print, cnc, cast or electronics, +}inside a folder with the project's name at the place the member chooses.
@ C3 edit
~ A-XCH-1 MUST write these files by default: cut, the cut list as CSV and the plans as PDF; laser, one DXF per sheet [-stock;-]{+stock, with the parts side by side at true size and 5 mm apart, named after the stock or, without one, after the measured thickness ("6 mm sheet.dxf");+} print, one 3MF; cast, the pattern's 3MF; cnc, a STEP file per part; Electronics, the wiring list.
@ C5 edit
~ A-XCH-1 MUST ask before [-replacing-]{+writing+} [-an-]{+into+} [-existing-]{+a+} [-folder,-]{+folder of the project's name that exists, then replace only files of the same names,+} and leave {+every +}other [-files-]{+file+} in it untouched.
@ C7 insert after C6
+ A-XCH-1 MUST make every file in memory before it writes the first, stop without a trace while it makes them, and write the files of one group all or none.
@ C8 insert after C7
+ A-UI-1 MUST use the folder and the quality of the project's last export, and write the 3MF for the slicer of the project's printer.

## Files

```diff
--- a/TC-3.md
+++ b/TC-3.md
@@ -9,3 +9,3 @@
 **Given** the mill stand,
-**when** Export ▸ By process opens,
+**when** File ▸ Export by process opens,
 **then** four rows show 12, 1 and 3 parts and 1 list with their file names, and the disk is unchanged.
--- a/prose.md
+++ b/prose.md
@@ -1,4 +1,4 @@
-**Requirement.** Export by process shows one row per way of making things, with the number of parts and the files it will write. Export all then makes a folder with the project's name, and inside it one folder per process: the cut list (CSV) and the plans (PDF) for cut parts, one DXF per sheet material for the laser, one 3MF for the printer, the pattern's 3MF for castings, a STEP file per CNC part, and the wiring list for electronics. If one group cannot be written, it says why and the others are written. An existing folder is replaced only after asking, and files HackCAD did not make are left alone.
+**Requirement.** Export by process shows one row per way of making things, with the number of parts and the files it will write. Export all then makes a folder with the project's name, and inside it one folder per process: the cut list (CSV) and the plans (PDF) for cut parts, one DXF per sheet material for the laser (true size, without an allowance for the width of the cut), one 3MF for the printer, the pattern's 3MF for castings, a STEP file per CNC part, and the wiring list for electronics. If one group cannot be written, it says why and the others are written. An existing folder is replaced only after asking, and only files with the same names are replaced: notes, and files of an earlier export that are not made any more, stay.
 
-**Rationale.** The example is the mill stand (SRC-23#p17): Cut, Laser, Print and Electronics in a folder `mill-stand`. The files for cast and CNC groups are not in that example and are assumed; G-code comes from the CAM workspace. Each format is written by its own exporter, so a group is listed as "nothing to write yet" until its exporter exists.
+**Rationale.** The example is the mill stand (SRC-23#p17): Cut, Laser, Print and Electronics in a folder `mill-stand`. The files for cast and CNC groups are not in that example and are assumed; G-code comes from the CAM workspace. Each format is written by its own exporter, so a group is listed as "nothing to write yet" until its exporter exists: today laser, print and cnc are written; the cut list, the plans, the pattern for castings and the wiring list come with their own requirements. The gap of 5 mm and the name without a stock are assumed.
 
```
