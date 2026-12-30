---
id: R-MOT-002.CR-1
target: R-MOT-002
kind: correction
version: pending
date: 2026-12-30
issue: 108
summary: "as built (#108): cylindrical joints too, default speeds, a run as one step of Undo that depends on the time alone"
from: 8857d7782345
to: 3e4882782be2
---

## Clauses

@ C1 edit
~ A-MOT-1 MUST let a motor, or any [-revolute-]{+revolute, slider+} or [-slider-]{+cylindrical+} joint, be driven at a constant [-speed, taking-]{+speed:+} the [-speed-]{+typed+} [-from-]{+one, else the one that+} the motor part [-where-]{+states,+} [-it-]{+else+} [-states-]{+60+} [-one.-]{+rpm or 10 mm/s.+}
@ C7 insert after C6
+ A-MOT-1 MUST run a driven joint until the member stops it or the mechanism cannot move further.
@ C8 insert after C7
+ A-MOT-1 MUST keep a whole run as one step of Undo.
@ C9 insert after C8
+ A-MOT-1 MUST place the parts of a run by the time that has passed alone, so that the same steps of time give the same positions.

## Files

```diff
--- a/TC-1.md
+++ b/TC-1.md
@@ -2,3 +2,3 @@
 id: TC-1
-title: N20 motor
+title: The speed of the part
 verifies: [C1, C4]
@@ -8,5 +8,5 @@
 
-**Given** a 60 rpm N20 motor on the crank of the 6, 30, 18, 28 mm linkage.
+**Given** a motor part that states 60 rpm on the crank of the 6, 30, 18, 28 mm linkage.
 
-**When** Drive ▸ Motor joint is chosen, and the crank is set to 90 degrees.
+**When** the crank is given a motor, and the crank is set to 90 degrees.
 
--- /dev/null
+++ b/TC-4.md
@@ -0,0 +1,13 @@
+---
+id: TC-4
+title: A run
+verifies: [C7, C8, C9]
+---
+
+**Runner.** GoogleTest (core); Qt Test (offscreen)
+
+**Given** the 6, 30, 18, 28 mm linkage with a driven crank, and a motor in the window with a clock that the test steps.
+
+**When** the crank is run twice through the same 50 steps, and the run in the window is stopped after some steps.
+
+**Then** both runs give the same positions, the document changes only when the run stops, and one Undo takes the parts back to where it began.
--- a/prose.md
+++ b/prose.md
@@ -2,3 +2,3 @@
 
-- The motion engine must let a motor, or any revolute or slider joint, be driven at a constant speed, taking the speed from the motor part where it states one.
+- The motion engine must let a motor, or any revolute, slider or cylindrical joint, be driven at a constant speed: the typed one, else the one that the motor part states, else 60 rpm or 10 mm/s.
 - The motion engine must refuse a speed that is not a finite number, and must treat a negative speed as the other direction.
@@ -7,2 +7,4 @@
 - The motion engine must report the joint value at which the mechanism cannot move further.
+- The motion engine must run a driven joint until the member stops it or the mechanism cannot move further, and must keep a whole run as one step of Undo.
+- The motion engine must place the parts of a run by the time that has passed alone, so that the same steps of time give the same positions.
 
```
