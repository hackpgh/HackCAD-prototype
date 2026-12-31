---
id: R-CAM-021.CR-1
target: R-CAM-021
kind: revision
version: pending
date: 2026-12-30
issue: "#95"
summary: "as built (#95): the simulation finds what could go wrong before a bit moves, plays the job in the view, estimates its run time and checks the grip; it names what it does not know"
from: 22ec2d163684
to: 01b80f0875b7
---

## Clauses

@ C3 edit
~ A-CAM-2 MUST estimate each setup's run time from the feeds, the rapid speed, acceleration, spindle starts and 30 s for each bit change, within 10% of {+an independent calculation that follows +}the [-reference-]{+same+} [-simulator.-]{+moves in small steps of time.+}

## Files

```diff
--- a/TC-3.md
+++ b/TC-3.md
@@ -12,2 +12,2 @@
 
-**Then** it is within 10% of the reference simulator, and the value includes 30 s for the change.
+**Then** it is within 10% of a calculation in the test that follows the same moves in small steps of time, and the value includes 30 s for the change.
--- a/prose.md
+++ b/prose.md
@@ -4,3 +4,3 @@
 - The simulation must show the state at any scrubber position within 100 ms, equal to the state reached by playing up to it.
-- The simulation must estimate each setup's run time from the feeds, the rapid speed, acceleration, spindle starts and 30 s for each bit change, within 10% of the reference simulator.
+- The simulation must estimate each setup's run time from the feeds, the rapid speed, acceleration, spindle starts and 30 s for each bit change, within 10% of an independent calculation that follows the same moves in small steps of time.
 - The app window must offer play, pause, single steps and the speeds 1x, 10x, 50x and fit to 30 s, and must move in steps when the system asks for reduced motion.
@@ -10,2 +10,4 @@
 
-**Verification.** A performance test in CI, GoogleTest for the time and the states, and Qt Test for the controls. Both setups of the router table play one after the other and show two run times.
+**As built.** The time counts the speeding up and slowing down of every move, 3 s for each start of the spindle (**assumed**) and 30 s for each bit change. Where the machine profile gives no acceleration it counts with 400 mm/s², and the result says so. It was compared with a second calculation in the tests only: no other simulator and no real machine was at hand. Playing takes from the picture only the tiles whose heights changed. The frame rate was measured on one Mac and not on the minimum hardware.
+
+**Verification.** A performance test, GoogleTest for the time and the states, and Qt Test for the controls. Both setups of the router table play one after the other and show two run times.
```
