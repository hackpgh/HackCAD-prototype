---
id: R-CAM-020.CR-2
target: R-CAM-020
kind: revision
version: pending
date: 2026-12-31
issue: "#94"
summary: "with two-sided jobs (#94): a cut that goes deeper into the board under the blank than intended is a gouge, a registration pin is kept 1 mm away from and counts as standing in the lower half of the blank"
from: f3232cef52af
to: 1e87fea8e16c
---

## Clauses

@ C15 insert after C1
+ A-CAM-2 MUST report a gouge where a cut goes more than 0.1 mm deeper into the board under the blank than its operation is meant to: 6 mm for the holes of registration pins.
@ C16 insert after C15
+ A-CAM-2 MUST report contact, or a distance of less than 1 mm, between the moving tool or holder and a registration pin, and MUST count the pin as standing in the lower half of the blank.

## Files

```diff
--- /dev/null
+++ b/TC-10.md
@@ -0,0 +1,13 @@
+---
+id: TC-10
+title: Both sides on registration pins
+verifies: [C15, C16, C14]
+---
+
+**Runner.** GoogleTest (core)
+
+**Given** a job with two setups on registration pins, as planned; one whose cut runs past a pin; one whose holder passes over a pin; and one whose pin hole goes deeper into the board.
+
+**When** each is simulated.
+
+**Then** the planned job has no finding, each other one has the finding with the name of the pin or of the board and its size, and the result says that the pins count as standing in the lower half of the blank.
--- /dev/null
+++ b/TC-11.md
@@ -0,0 +1,13 @@
+---
+id: TC-11
+title: Random turns
+verifies: [C1, C2, C16]
+---
+
+**Runner.** GoogleTest (core)
+
+**Given** 24 random jobs with two setups: blanks, parts, zeros, turns and pins off the centre.
+
+**When** both setups are simulated.
+
+**Then** what is left on both sides is what a separate sweep of the bit through the turned blank leaves, and no finding is reported.
--- a/prose.md
+++ b/prose.md
@@ -3,2 +3,4 @@
 - The simulation must report a gouge where the tool cuts more than 0.1 mm into the finished part.
+- The simulation must report a gouge where a cut goes more than 0.1 mm deeper into the board under the blank than its operation is meant to: 6 mm for the holes of registration pins.
+- The simulation must report contact, or a distance of less than 1 mm, between the moving tool or holder and a registration pin, and must count the pin as standing in the lower half of the blank.
 - The simulation must report uncut stock where more than 0.1 mm is left in a place that an operation was to clear, and must list what the shape of the chosen bit leaves (the rounding in inside corners, and the round ends and the ridges of engraved lines) as a note, not as a finding.
@@ -16,3 +18,3 @@
 
-**As built.** The simulation runs in the core on the processor alone, on a field of heights with cells of 0.1 mm, and starts from the blank that the earlier setups leave. A click on a point, a drill or a bit with a slope is taken with its real shape. When the memory for the cells would pass 3 GiB the run fails as "not simulated". Values that nobody published are **assumed**, and the result names them: a holder 35 mm wide, 400 mm/s² where the machine profile gives no acceleration, and 118° for the point of a drill. What it cannot know is listed with every result: a bit that bends, wobbles or is worn, a part or an offcut that comes loose, a blank of another size than entered, a zero that is set wrong, and clamps that nobody placed. The moves that a G-code program adds, such as those before the first cut, are not among the moves that are checked (#96).
+**As built.** The simulation runs in the core on the processor alone, on a field of heights with cells of 0.1 mm, and starts from the blank that the earlier setups leave. A click on a point, a drill or a bit with a slope is taken with its real shape. When the memory for the cells would pass 3 GiB the run fails as "not simulated". Values that nobody published are **assumed**, and the result names them: a holder 35 mm wide, 400 mm/s² where the machine profile gives no acceleration, and 118° for the point of a drill. What it cannot know is listed with every result: a bit that bends, wobbles or is worn, a part or an offcut that comes loose, a blank of another size than entered, a zero that is set wrong, and clamps that nobody placed. The moves that a G-code program adds, such as those before the first cut, are not among the moves that are checked (#96). Jobs with two sides (#94): every setup is simulated on the blank as it lies after the turn of R-CAM-018, with the pin holes in it. The pins stand in every setup after the one that drills them, unless the blank stays as it lies. Nobody can measure how far a pin really stands out, so the result says which height was counted, and names a blank that nothing holds in its place.
 
```
