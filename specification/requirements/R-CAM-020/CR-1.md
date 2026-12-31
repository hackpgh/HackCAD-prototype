---
id: R-CAM-020.CR-1
target: R-CAM-020
kind: revision
version: pending
date: 2026-12-30
issue: "#95"
summary: "as built (#95): the simulation finds what could go wrong before a bit moves, plays the job in the view, estimates its run time and checks the grip; it names what it does not know"
from: 9f607c5a24c2
to: f3232cef52af
---

## Clauses

@ C3 edit
~ A-CAM-2 MUST list {+what +}the [-rounding-]{+shape+} [-that-]{+of+} the chosen bit leaves {+(the rounding +}in inside [-corners-]{+corners, and the round ends and the ridges of engraved lines)+} as a note, not as a finding.
@ C14 insert after C13
+ A-CAM-2 MUST name with every result what it does not know or did not check, such as an axis whose travel the machine profile does not give.

## Files

```diff
--- a/TC-1.md
+++ b/TC-1.md
@@ -8,3 +8,3 @@
 
-**Given** a 6 mm deep pocket in a part, with the operation set to 7 mm.
+**Given** a 6 mm deep pocket in a part, with a path that goes to 7 mm. (HackCAD refuses to plan a pocket that is deeper than drawn, so the test lowers the finished path.)
 
--- a/TC-7.md
+++ b/TC-7.md
@@ -10,3 +10,3 @@
 
-**When** they are simulated with the GPU and without it, at 1x and at 50x.
+**When** they are simulated without a picture, and with one that is played at 1x and at 50x. (No part of the check uses the GPU.)
 
--- a/TC-9.md
+++ b/TC-9.md
@@ -8,6 +8,6 @@
 
-**Given** a job with the gouge of TC-1.
+**Given** a job whose outline runs on its line instead of outside it, which is a gouge, and a clamp that stands in the pocket.
 
-**When** its line is clicked.
+**When** the line of each finding is clicked.
 
-**Then** the scrubber is at the move, the place is in view, hatched in red, and the pocket operation is selected.
+**Then** the scrubber is at the move, the place is in view, hatched in red, and the operation of the finding is selected.
--- a/prose.md
+++ b/prose.md
@@ -3,3 +3,3 @@
 - The simulation must report a gouge where the tool cuts more than 0.1 mm into the finished part.
-- The simulation must report uncut stock where more than 0.1 mm is left in a place that an operation was to clear, and must list the rounding that the chosen bit leaves in inside corners as a note, not as a finding.
+- The simulation must report uncut stock where more than 0.1 mm is left in a place that an operation was to clear, and must list what the shape of the chosen bit leaves (the rounding in inside corners, and the round ends and the ridges of engraved lines) as a note, not as a finding.
 - The simulation must report every rapid move during which any part of the tool or the holder touches stock that is still there at that moment.
@@ -11,2 +11,3 @@
 - The simulation must store with its result a fingerprint of every input (stock, part, workholding, zero, setups, operations, tools, feeds, toolpaths and machine profile), and must report "not simulated" if the run was cancelled, failed or ran out of memory.
+- The simulation must name with every result what it does not know or did not check, such as an axis whose travel the machine profile does not give.
 - The app window must move the scrubber, the view and the selected operation to a finding when it is clicked.
@@ -15,2 +16,4 @@
 
-**Verification.** GoogleTest keeps a pair of jobs for each kind, one wrong and one right, and runs them with the GPU switched off as well. Cancelled and failed runs are tested as "not simulated". A job made to contain each problem is caught, and its corrected twin is clean.
+**As built.** The simulation runs in the core on the processor alone, on a field of heights with cells of 0.1 mm, and starts from the blank that the earlier setups leave. A click on a point, a drill or a bit with a slope is taken with its real shape. When the memory for the cells would pass 3 GiB the run fails as "not simulated". Values that nobody published are **assumed**, and the result names them: a holder 35 mm wide, 400 mm/s² where the machine profile gives no acceleration, and 118° for the point of a drill. What it cannot know is listed with every result: a bit that bends, wobbles or is worn, a part or an offcut that comes loose, a blank of another size than entered, a zero that is set wrong, and clamps that nobody placed. The moves that a G-code program adds, such as those before the first cut, are not among the moves that are checked (#96).
+
+**Verification.** GoogleTest keeps a pair of jobs for each kind, one wrong and one right, and runs them with and without drawing a picture, at 1x and at 50x; no part of the check uses the GPU. A sweep of the bit that is worked out apart from it in the test checks what is left. Cancelled and failed runs are tested as "not simulated". A job made to contain each problem is caught, and its corrected twin is clean.
```
