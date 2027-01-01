---
id: R-ELEC-020.CR-1
target: R-ELEC-020
kind: revision
version: pending
date: 2026-12-31
issue: "#117"
summary: "as built (#117): KiCad 9 and 10; what is not taken over is named; when a reload starts and waits; what a copy leaves out; Link a KiCad file works; the link is kept with the board"
from: 229c62945387
to: d471cd787833
---

## Clauses

@ C2 edit
~ A-XCH-1 MUST accept files of the current and the previous major version of KiCad, recognised by the version number in the file against one table in the code, and refuse others with `kicad_version_not_supported` and the version [-found.-]{+found; these are KiCad 9 and 10.+}
@ C3 edit
~ A-XCH-1 MUST take a component's body from its STEP model when that file is [-found,-]{+found in the board's folder or in the 3D model folders of an installed KiCad,+} and otherwise from its courtyard with the library height for the same footprint name or 2 mm, marked as estimated.
@ C9 edit
~ A-UI-1 MUST show a linked board with [-a lock, -]the violet chip "Linked · KiCad" {+with a lock +}in the [-tree-]{+tree, on a row of its own under the board,+} and{+ in the+} panel, and all editing tools disabled.

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -2,3 +2,3 @@
 
-- Files of the current and the previous major KiCad version are read. Other versions are refused with the version found and the advice to link a STEP export.
+- Files of the current and the previous major KiCad version are read: 10 and 9 when this was built. Other versions are refused with the version found and the advice to link a STEP export.
 - A part's body is its STEP model if that file is on the computer. Otherwise it is a box from its courtyard, with a height from HackCAD's library or 2 mm, marked "estimated".
@@ -7,4 +7,8 @@
 - A damaged file is refused and nothing is added.
+- What is in the file but not taken over is named with its kind and its place, for example an outline that is not closed, an unknown layer, a copper area or a 3D model that is not on this computer.
+- The file is read by a process of its own with limits on size, depth and counts. Above 400 pad holes none of them is cut into the 3D board, and above 20,000 pieces the traces are left out; both are said.
+- The parts of a linked board do not join the project's netlist, so they cannot be wired here. Make a copy (R-ELEC-022) brings them in.
+- Like a drawn board, a linked one is not offered on a mounting plate.
 
-The board has a lock and a violet chip "Linked · KiCad". Any attempt to edit it answers "This board comes from KiCad. Change it there, or click Make a copy."
+The board has a violet chip "Linked · KiCad" with a lock. Any attempt to edit it answers "This board comes from KiCad. Change it there, or click Make a copy."
 
@@ -12,2 +16,2 @@
 
-**Verification.** Core tests read sample files of both versions, a STEP export and broken files. A shell test links the handheld board as in step 2b.
+**Verification.** Core tests read sample files of both versions, a STEP export and broken files. A shell test links the handheld board as in step 2b. The sample files were written for the tests from the public description of the format; no file saved by KiCad itself has been tried.
```
