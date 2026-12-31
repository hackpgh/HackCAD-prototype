---
id: R-FAB-003.CR-4
target: R-FAB-003
kind: revision
version: pending
date: 2026-12-30
issue: "#418"
summary: "as built (#418): one count for every list: the cut list, lumber order, sheet layout, plan set, print quantities and export by process count each part as often as it is placed in Assembly, and name the drawn parts that are not placed"
from: 4d241b45b4d5
to: a6b4b3f41ab3
---

## Clauses

@ C3 edit
~ A-XCH-1 MUST write these files by default: cut, the cut list as CSV and the plans as PDF; laser, one DXF per sheet stock, with {+each part as often as it is placed, by +}the [-parts-]{+count of R-ASM-010, and at least once,+} side by side at true size and 5 mm apart, named after the stock or, without one, after the measured thickness ("6 mm sheet.dxf"); print, one 3MF; cast, the pattern's 3MF; cnc, a STEP file per part; Electronics, the wiring list.
@ C6 edit
~ A-UI-1 MUST show every group with the number of [-its-]{+parts+} [-bodies,-]{+to make,+} their [-names-]{+names, its files,+} and [-its-]{+the+} [-files-]{+drawn parts that are not placed in Assembly while others are,+} before anything is written.

## Files

```diff
--- /dev/null
+++ b/TC-5.md
@@ -0,0 +1,13 @@
+---
+id: TC-5
+title: As often as placed
+verifies: [C3, C6]
+---
+
+**Runner.** GoogleTest (core) and Qt Test (shell)
+
+**Given** laser and cut parts placed several times, and one that is not placed.
+
+**When** the groups are listed and the laser file is made.
+
+**Then** the groups count every placing, the file has that many outlines side by side, and the window names the part that is not placed.
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,2 @@
-**Requirement.** Export by process shows one row per way of making things, with the number of parts and the files it will write. Export all then makes a folder with the project's name, and inside it one folder per process: the cut list (CSV) and the plans (PDF) for cut parts, one DXF per sheet material for the laser (true size, without an allowance for the width of the cut), one 3MF for the printer, the pattern's 3MF for castings, a STEP file per CNC part, and the wiring list for electronics. If one group cannot be written, it says why and the others are written. An existing folder is replaced only after asking, and only files with the same names are replaced: notes, and files of an earlier export that are not made any more, stay.
+**Requirement.** Export by process shows one row per way of making things, with the number of parts and the files it will write. Export all then makes a folder with the project's name, and inside it one folder per process: the cut list (CSV) and the plans (PDF) for cut parts, one DXF per sheet material for the laser (true size, without an allowance for the width of the cut), one 3MF for the printer, the pattern's 3MF for castings, a STEP file per CNC part, and the wiring list for electronics. If one group cannot be written, it says why and the others are written. A part placed four times counts as four parts, and the laser file has it four times; the window names the drawn parts that are not placed while others are. Those are not in the cut list, and the laser file has them once. For the CNC there is one STEP file per part, however often it is placed. An existing folder is replaced only after asking, and only files with the same names are replaced: notes, and files of an earlier export that are not made any more, stay.
 
```
