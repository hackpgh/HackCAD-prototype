---
id: R-ELEC-016.CR-2
target: R-ELEC-016
kind: correction
version: pending
date: 2026-12-31
issue: 125
summary: "As built (#125): the night light has 8 holes of 0.9 mm, 30 of 1.0 mm and 2 of 1.2 mm, so five operations; what the revision mark counts, Update job and the gaps are described as built"
from: 81b4ab29d2d6
to: 810915da7b91
---

## Clauses

@ V1 edit
~ The night light gives one setup with [-12-]{+8+} holes of 0.9 [-mm and-]{+mm,+} 30 of 1.0{+ mm and 2 of 1.2+} mm and, on a machine that can change tools during a job, one G-code file; moving a part afterwards marks the job as out of date.

## Files

```diff
--- a/TC-1.md
+++ b/TC-1.md
@@ -7,2 +7,2 @@
 GoogleTest.
-Given the stored night light on a 70 × 50 mm single-sided board, with the two pads of its later jumper placed as plain 0.9 mm pads, when the snapshot is taken, then it has copper on one side in 6 nets, 12 holes of 0.9 mm then 30 holes of 1.0 mm, an outline of 70 × 50 mm, thickness 1.6 mm, and clearance 0.4 mm.
+Given the night light on a 70 × 50 mm board with copper on the bottom, when the snapshot is taken, then it has copper on one side in 6 nets, 8 holes of 0.9 mm, then 30 of 1.0 mm, then 2 of 1.2 mm, an outline of 70 × 50 mm, thickness 1.6 mm, and clearance 0.4 mm.
--- a/TC-3.md
+++ b/TC-3.md
@@ -7,3 +7,3 @@
 Qt Test.
-Given the clean night light and a Ready test profile with mid-job tool changes, when Mill this board is clicked, then the CAM tab shows one setup with four operations (isolation, 0.9 mm drills, 1.0 mm drills, outline), and posting writes exactly 1 file.
+Given the clean night light and a Ready test profile with mid-job tool changes, when Mill this board is clicked, then the CAM tab shows one setup with five operations (isolation, 0.9 mm drills, 1.0 mm drills, 1.2 mm drills, outline), and posting writes exactly 1 file.
 Given the double-sided handheld board, then there are two setups and posting writes 2 files.
--- a/TC-4.md
+++ b/TC-4.md
@@ -7,3 +7,3 @@
 GoogleTest.
-Given a bit that needs 0.40 mm and a fixture report of a 0.28 mm gap at a known position, then the board lists one gap mark there with 0.28 and 0.40.
-When the trace is moved and a new report has no gaps, then the list is empty.
+Given a board with its milling job and a bit that needs 0.40 mm, when two traces are drawn with a 0.28 mm gap at a known position, then the board lists one gap mark there with 0.28 and 0.40.
+When the trace is taken away, then the list is empty.
--- a/prose.md
+++ b/prose.md
@@ -8,3 +8,5 @@
 
-For the night light the operations are isolation, 0.9 mm drills (12 holes), 1.0 mm drills (30 holes), and the outline last.
+For the night light the operations are isolation, 0.9 mm drills (8 holes), 1.0 mm drills (30 holes), 1.2 mm drills (2 holes of the button), and the outline last.
+
+**As built (#125).** The counts above are those of the night light that comes with HackCAD; jumper pads follow with the jumpers (#129). Copper on a board is traces, pads and vias; there are no filled areas and no copper text. The revision mark counts what is milled: copper with its nets, holes, outline, cut-outs, thickness, rules, bit and depth, rounded to 0.00001 mm; names and silkscreen do not count, and undoing the edit makes the job current again. The gaps are worked out from the board as it is now, also before the job is updated. Update job brings back an operation that the member deleted (switching it off keeps it off). When copper comes to a side that had none, or the last copper leaves a side, the job needs other setups, so HackCAD asks before it makes the job anew. What the job leaves out is listed with its place and does not stop the job. Mill this board never makes a second job for a board that has one.
 
```
