---
id: R-CAM-030.CR-2
target: R-CAM-030
kind: correction
version: pending
date: 2026-12-31
issue: 97
summary: "as built (#97): the test begins with 1 mm moves and names what to expect; Z is measured too, within 0.3 mm; every test has a number; a bad test takes the confirmation back; what posts a job says that a machine is untested"
from: 71e79033f995
to: 675e7fa8b0d4
---

## Clauses

@ C1 edit
~ A-CAM-3 MUST write a test {+that begins +}with{+ single slow moves of 1 mm along Z, X and Y, each followed by a wait, and then draws+} a 50 mm [-square,-]{+square and+} a 50 mm circle and [-a-]{+moves Z by+} 10 [-mm-]{+mm, with the square, the circle and the+} Z [-movement, with every point-]{+movement+} at least 10 mm above{+ zero, no point below+} zero, no spindle start, no bit change, and a feed of at most 500 mm/min or the machine's maximum if that is lower.
@ C2 edit
~ A-CAM-3 MUST refuse to write the test while any travel, feed or unit is missing, or when the travel is too small for it (60 mm in X and Y, [-25-]{+35+} mm in Z).
@ C5 edit
~ A-PROF-1 MUST correct [-an axis's-]{+the+} scale{+ of X, Y and Z+} by intended [-size-]{+length+} / measured [-size-]{+length+} when the difference is 5% or less.
@ C6 replace
- A-PROF-1 MUST refuse to correct a larger difference, sending the member back to the units.
+ A-PROF-1 MUST refuse to correct a larger difference, sending the member back to the units and naming the steps per millimetre in the controller as the usual cause; a test that was stopped because the machine went much too far MUST be reportable without lengths, with the same result.
@ C7 edit
~ A-PROF-1 MUST record the air cut as confirmed only when every axis moved the right way, both sides measure 50 mm within 0.5 mm, {+the Z movement measures 10 mm within 0.3 mm, +}and the circle was round, all in the same [-test-]{+test, which is the one saved last+} and after the last correction.
@ C9 insert after C8
+ A-CAM-3 MUST give every test of a machine a number that no earlier test of it had, in the file's name and in its first line, and A-PROF-1 MUST refuse a report with another number than that of the test saved last.
@ C10 insert after C9
+ A-PROF-1 MUST take a confirmation back when a later test is reported as bad, also for a machine that comes with HackCAD.
@ C11 insert after C10
+ A-CAM-3 MUST state in the test's heading its units, the free room to measure around the zero, how far and how long the first moves go, and that the member stops it when one goes on, goes much farther or goes the wrong way.
@ C12 insert after C11
+ A-CAM-3 and A-UI-1 MUST say in the heading of every file of a job, when posting, before the first cut for real, and on the setup sheet that no air-cut test confirms the machine, as long as none does.

## Files

```diff
--- a/TC-1.md
+++ b/TC-1.md
@@ -12,2 +12,2 @@
 
-**Then** the interpreter finds the square, the circle and the Z movement, the lowest Z is 10 mm, the highest feed is 500 mm/min, and there is no M3, M4 or bit change.
+**Then** the interpreter finds the square, the circle and the Z movement, the lowest Z while drawing is 10 mm and no point is below zero, the highest feed is 500 mm/min, the first moves of Z, X and Y are 1 mm long at 10 mm/min with a wait of 5 s after each, and there is no M3, M4 or bit change.
--- a/TC-4.md
+++ b/TC-4.md
@@ -2,3 +2,3 @@
 id: TC-4
-title: Scale or units
+title: Scale, or units and steps
 verifies: [C5, C6]
@@ -12,2 +12,2 @@
 
-**Then** 49.0 gives a scale of 1.0204 and a new test; the other two leave the scale at 1 and send the member to the units.
+**Then** 49.0 gives a scale of 1.0204 and a new test; the other two leave the scale at 1, send the member to the units and name the steps per millimetre. A Z movement of 9.6 mm is corrected to a scale of 1.0417, one of 9.8 mm is right, and one of 20 mm changes nothing.
--- /dev/null
+++ b/TC-6.md
@@ -0,0 +1,13 @@
+---
+id: TC-6
+title: A machine with wrong values
+verifies: [C1, C11]
+---
+
+**Runner.** GoogleTest (core)
+
+**Given** simulated machines that take millimetres for inches, go twice as far as told, or run Z backwards, each stopped at the end of its first short move.
+
+**When** the test file runs on them.
+
+**Then** the first is 25.4 mm above the zero after 6 s, within the free room that the heading asks for, the second has gone 2 mm, the third 1 mm down, and the heading named the 1 mm and the time to expect.
--- /dev/null
+++ b/TC-7.md
@@ -0,0 +1,13 @@
+---
+id: TC-7
+title: Which test, and a later one that fails
+verifies: [C9, C10]
+---
+
+**Runner.** GoogleTest (core)
+
+**Given** a machine that is Ready, also the one that comes with HackCAD, and two test files saved after each other.
+
+**When** the first number is reported, and then the second with X the wrong way.
+
+**Then** the first is refused and nothing changes; the second flips X and leaves the machine Not ready.
--- /dev/null
+++ b/TC-8.md
@@ -0,0 +1,13 @@
+---
+id: TC-8
+title: An untested machine says so
+verifies: [C12]
+---
+
+**Runner.** GoogleTest (core), Qt Test (shell)
+
+**Given** a job for the machine that comes with HackCAD, with no air-cut test on it.
+
+**When** it is posted, and again after a test was confirmed.
+
+**Then** the heading, the dialog, the question before cutting for real and the setup sheet say that nobody has tested the machine, and none of them does afterwards.
--- a/prose.md
+++ b/prose.md
@@ -2,9 +2,12 @@
 
-- The G-code post must write a test with a 50 mm square, a 50 mm circle and a 10 mm Z movement, with every point at least 10 mm above zero, no spindle start, no bit change, and a feed of at most 500 mm/min or the machine's maximum if that is lower.
-- The G-code post must refuse to write the test while any travel, feed or unit is missing, or when the travel is too small for it (60 mm in X and Y, 25 mm in Z).
+- The G-code post must write a test that begins with single slow moves of 1 mm along Z, X and Y, each followed by a wait, and then draws a 50 mm square and a 50 mm circle and moves Z by 10 mm, with these at least 10 mm above zero, no point below zero, no spindle start, no bit change, and a feed of at most 500 mm/min or the machine's maximum if that is lower.
+- The G-code post must refuse to write the test while any travel, feed or unit is missing, or when the travel is too small for it (60 mm in X and Y, 35 mm in Z).
 - The G-code post must be able to write the test for a profile whose only missing parts are the bit-change block and the air-cut confirmation, because the test uses neither.
 - The profile store must reverse an axis that the member reports as moving the wrong way.
-- The profile store must correct an axis's scale by intended size / measured size when the difference is 5% or less, and must refuse to correct a larger difference, sending the member back to the units.
-- The profile store must record the air cut as confirmed only when every axis moved the right way, both sides measure 50 mm within 0.5 mm, and the circle was round, all in the same test and after the last correction.
+- The profile store must correct the scale of X, Y and Z by intended length / measured length when the difference is 5% or less, and must refuse to correct a larger difference, sending the member back to the units and naming the steps per millimetre in the controller as the usual cause. A test that was stopped because the machine went much too far must be reportable without lengths.
+- The profile store must record the air cut as confirmed only when every axis moved the right way, both sides measure 50 mm within 0.5 mm, the Z movement measures 10 mm within 0.3 mm, and the circle was round, all in the same test, which is the one saved last and after the last correction.
 - The profile store must require a new test after any change to travel, units, axis directions, scales or the start block.
+- The G-code post must give every test a number, in the file's name and its first line, and the profile store must refuse a report on any other test than the last. A later bad test must take a confirmation back, also for a machine that comes with HackCAD.
+- The heading of the test must state its units, the free room to measure around the zero, what the first moves do and how long they take, and when to stop.
+- The heading of every job file, the post dialog, the question before cutting for real and the setup sheet must say that no air-cut test confirms the machine, as long as none does.
 
@@ -12,2 +15,4 @@
 
+**As built.** A controller that takes millimetres for inches turns 1 mm into 25.4 mm and 10 mm/min into 254 mm/min: about 4 mm in a second for 6 s, which a member sees and can stop; the rest of the test begins only after all three short moves. The room is measured with a ruler, because a travel that was typed wrong would give a wrong starting place. Z stands still for 20 s before and after its 10 mm move, to be measured. The 0.3 mm suit a caliper, which reads a tenth of a millimetre; a ruler reads about half of one, so that a second test may be needed. The 1 mm, 5 s, 20 s and 0.3 mm are assumed. The files state their units themselves, so that other units in the profile seldom change where a machine goes; the steps per millimetre in its controller do.
+
 **Verification.** GoogleTest checks the text with the separate interpreter and applies corrections. The manual test runs on the Shapeoko, set up as if it were unknown. A machine with X reversed passes on the second test, and its circle still runs in the right direction.
```
