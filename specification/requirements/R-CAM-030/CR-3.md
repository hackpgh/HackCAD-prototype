---
id: R-CAM-030.CR-3
target: R-CAM-030
kind: correction
version: pending
date: 2026-12-31
issue: 97
summary: "as built (#97): stops instead of waits, a middle move that is judged by eye, Z measured over 20 mm, a failure is shared, a result that cannot be saved"
from: 675e7fa8b0d4
to: 3b859299dbd4
---

## Clauses

@ C1 edit
~ A-CAM-3 MUST write a test that [-begins with single slow -]moves [-of-]{+in this order: up, right and back by+} 1 mm [-along-]{+each,+} [-Z, X-]{+single+} and [-Y,-]{+slow,+} each followed by a wait, and {+a stop (M0); up, right and back by 4 mm each at no more than 60 mm/min, and a stop; up by 20 mm, and a stop; +}then [-draws-]{+over the front-left corner, down by 15 mm,+} a 50 mm [-square and-]{+square,+} a 50 mm circle and [-moves Z-]{+up+} by [-10-]{+15+} mm, with the [-square, the circle-]{+square+} and the [-Z movement at least-]{+circle+} 10 mm above zero, no point below zero, no spindle start, no bit change, and a feed of at most 500 mm/min or the machine's maximum if that is lower.
@ C5 edit
~ A-PROF-1 MUST correct the scale of X, Y and Z by intended length / measured length when the difference is {+more than 0.5 mm, which is what a ruler can tell, and +}5% or less.
@ C7 edit
~ A-PROF-1 MUST record the air cut as confirmed only when every axis moved the right way, both sides measure 50 mm within 0.5 mm, the Z movement {+between the second and the third stop +}measures [-10-]{+20+} mm within [-0.3-]{+0.5+} mm, and the circle was round, all in the same test, which is the one saved last and after the last [-correction.-]{+correction; and MUST say what the error that can remain means in a deep cut.+}
@ C9 edit
~ A-CAM-3 MUST give every test of a machine a number that no earlier test of it had, in the file's name and in its first line, {+A-UI-1 MUST ask for the number in the first line of the file on the controller, +}and A-PROF-1 MUST refuse a report with another number than that of the test saved last.
@ C11 edit
~ A-CAM-3{+ and A-UI-1+} MUST [-state-]{+state,+} in the test's heading [-its-]{+and+} [-units,-]{+in the wizard,+} the free room to measure around the zero, [-how-]{+all+} [-far-]{+moves+} and [-how-]{+stops+} [-long-]{+of+} the [-first-]{+file+} [-moves-]{+in+} [-go,-]{+the order of the file, that the member takes the hands away before resuming,+} and that the member stops it when one goes [-on,-]{+the wrong way,+} goes much [-farther-]{+farther, does not stand still after the first millimetre,+} or [-goes-]{+moves on by itself at a stop; and that+} the [-wrong-]{+test+} [-way.-]{+ends when one axis is more than 6 mm from the zero at the second stop. The heading MUST state the units.+}
@ C12 edit
~ A-CAM-3 and A-UI-1 MUST say in the heading of every file of a job, when posting, before the first cut for real, and on the setup sheet that no air-cut test confirms the machine, as long as none [-does.-]{+does, and that a test was saved and never reported, as long as that is so.+}
@ C13 insert after C12
+ A-PROF-1 MUST, when a test of a machine from the space library is reported as bad, take the confirmation from the machine in the space library too, as a new version with who, when and what was wrong, without changing its other values and with the version before kept; MUST NOT do so when somebody has changed that machine since; and MUST tell the member whether the others are warned, and if not, why.
@ C14 insert after C13
+ A-PROF-1 MUST, when a bad result cannot be saved, count the machine as not ready until HackCAD is closed or the result is saved, and say so.
@ C15 insert after C14
+ A-CAM-3 MUST read every test file back before it is saved, and refuse one in which a stop, a wait or a slow move of the beginning is missing or something moves between a stop and its resume.

## Files

```diff
--- a/TC-1.md
+++ b/TC-1.md
@@ -12,2 +12,2 @@
 
-**Then** the interpreter finds the square, the circle and the Z movement, the lowest Z while drawing is 10 mm and no point is below zero, the highest feed is 500 mm/min, the first moves of Z, X and Y are 1 mm long at 10 mm/min with a wait of 5 s after each, and there is no M3, M4 or bit change.
+**Then** the interpreter finds the square, the circle and the Z movement, the lowest Z while drawing is 10 mm and no point is below zero, the highest feed is 500 mm/min, the first moves of Z, X and Y are 1 mm long at 10 mm/min with a wait of 5 s after each, the next ones 4 mm at 60 mm/min or less, the file stops before every longer move and nothing moves by itself after a stop, and there is no M3, M4 or bit change.
--- /dev/null
+++ b/TC-10.md
@@ -0,0 +1,9 @@
+---
+id: TC-10
+title: A bad result that cannot be saved
+verifies: [C14]
+---
+**Runner.** GoogleTest (core), Qt Test (shell)
+**Given** a Ready machine and a folder that cannot be written to.
+**When** a bad test is reported.
+**Then** the wizard shows the result and that it is not saved, the machine is Not ready until HackCAD is closed, and saving it later makes that last.
--- a/TC-4.md
+++ b/TC-4.md
@@ -12,2 +12,2 @@
 
-**Then** 49.0 gives a scale of 1.0204 and a new test; the other two leave the scale at 1, send the member to the units and name the steps per millimetre. A Z movement of 9.6 mm is corrected to a scale of 1.0417, one of 9.8 mm is right, and one of 20 mm changes nothing.
+**Then** 49.0 gives a scale of 1.0204 and a new test; the other two leave the scale at 1, send the member to the units and name the steps per millimetre. A Z movement of 19.2 mm instead of 20 is corrected to a scale of 1.0417, one of 19.5 mm is right, and one of 40 mm changes nothing.
--- a/TC-6.md
+++ b/TC-6.md
@@ -3,3 +3,3 @@
 title: A machine with wrong values
-verifies: [C1, C11]
+verifies: [C1, C11, C15]
 ---
@@ -8,6 +8,4 @@
 
-**Given** simulated machines that take millimetres for inches, go twice as far as told, or run Z backwards, each stopped at the end of its first short move.
-
-**When** the test file runs on them.
-
-**Then** the first is 25.4 mm above the zero after 6 s, within the free room that the heading asks for, the second has gone 2 mm, the third 1 mm down, and the heading named the 1 mm and the time to expect.
+**Given** simulated machines whose axes go up to 30 times too far, take millimetres for inches, or run backwards, Z included.
+**When** the test file runs on them, up to the stop at which the heading tells the member to end the test.
+**Then** they stay within the least free room of the heading: up to 30 times too far until the first stop, up to 6 times until the second, and up to 1.2 times to the end. A file that lacks a stop, a wait or a slow move, or that moves between a stop and its resume, is refused. Heading and wizard tell the moves in the order of the file.
--- a/TC-8.md
+++ b/TC-8.md
@@ -12,2 +12,2 @@
 
-**Then** the heading, the dialog, the question before cutting for real and the setup sheet say that nobody has tested the machine, and none of them does afterwards.
+**Then** the heading, the dialog, the question before cutting for real and the setup sheet say that nobody has tested the machine, and none of them does afterwards. After another test file was saved, they say that it was never reported.
--- /dev/null
+++ b/TC-9.md
@@ -0,0 +1,9 @@
+---
+id: TC-9
+title: A shared machine that fails
+verifies: [C13]
+---
+**Runner.** GoogleTest (core)
+**Given** a machine in the space library with a confirmed test, and a member who tests it again.
+**When** the member reports that X went the wrong way; and once more after somebody else has shared another version.
+**Then** the first time the machine in the space library is Not ready for everybody, with a new version that names the member and what was wrong, and its other values are unchanged. The second time the version of the other stays as it is, and the member reads that the others are not warned.
--- a/prose.md
+++ b/prose.md
@@ -2,3 +2,3 @@
 
-- The G-code post must write a test that begins with single slow moves of 1 mm along Z, X and Y, each followed by a wait, and then draws a 50 mm square and a 50 mm circle and moves Z by 10 mm, with these at least 10 mm above zero, no point below zero, no spindle start, no bit change, and a feed of at most 500 mm/min or the machine's maximum if that is lower.
+- The G-code post must write a test that goes up, right and back by 1 mm each, slowly and with a wait after each, then by 4 mm each at 60 mm/min or less, then up by 20 mm, and stops (M0) after each of these three parts. Then it draws a 50 mm square and a 50 mm circle 10 mm above zero. No point is below zero, the spindle is not started, no bit is changed, and the feed is at most 500 mm/min or the machine's maximum if that is lower. The file is read back, and refused when a stop, a wait or a slow move is missing.
 - The G-code post must refuse to write the test while any travel, feed or unit is missing, or when the travel is too small for it (60 mm in X and Y, 35 mm in Z).
@@ -6,8 +6,10 @@
 - The profile store must reverse an axis that the member reports as moving the wrong way.
-- The profile store must correct the scale of X, Y and Z by intended length / measured length when the difference is 5% or less, and must refuse to correct a larger difference, sending the member back to the units and naming the steps per millimetre in the controller as the usual cause. A test that was stopped because the machine went much too far must be reportable without lengths.
-- The profile store must record the air cut as confirmed only when every axis moved the right way, both sides measure 50 mm within 0.5 mm, the Z movement measures 10 mm within 0.3 mm, and the circle was round, all in the same test, which is the one saved last and after the last correction.
+- The profile store must correct the scale of X, Y and Z by intended length / measured length when the difference is more than 0.5 mm and 5% or less, and must refuse to correct a larger difference, sending the member back to the units and naming the steps per millimetre in the controller as the usual cause. A test that was stopped because the machine went much too far must be reportable without lengths.
+- The profile store must record the air cut as confirmed only when every axis moved the right way, both sides measure 50 mm within 0.5 mm, the Z movement between the second and the third stop measures 20 mm within 0.5 mm, and the circle was round, all in the same test, which is the one saved last and after the last correction. It must say what the error that can remain means in a deep cut.
 - The profile store must require a new test after any change to travel, units, axis directions, scales or the start block.
-- The G-code post must give every test a number, in the file's name and its first line, and the profile store must refuse a report on any other test than the last. A later bad test must take a confirmation back, also for a machine that comes with HackCAD.
-- The heading of the test must state its units, the free room to measure around the zero, what the first moves do and how long they take, and when to stop.
-- The heading of every job file, the post dialog, the question before cutting for real and the setup sheet must say that no air-cut test confirms the machine, as long as none does.
+- The G-code post must give every test a number, in the file's name and its first line. The member is asked for the number in the first line of the file on the controller, and the profile store must refuse a report on any other test than the last. A later bad test must take a confirmation back, also for a machine that comes with HackCAD.
+- The heading of the test and the wizard must tell the free room to measure around the zero, all moves and stops in the order of the file, and when to stop. The heading states the units.
+- The heading of every job file, the post dialog, the question before cutting for real and the setup sheet must say that no air-cut test confirms the machine, as long as none does, and that a test was saved and never reported.
+- When a shared machine fails a test, the profile store must take the confirmation from the machine in the space library too, as a new version with who, when and what was wrong. It must not do so when somebody has changed that machine since. The member is told whether the others are warned.
+- When a bad result cannot be saved, the machine must count as not ready until HackCAD is closed or the result is saved, and the member is told.
 
@@ -15,3 +17,3 @@
 
-**As built.** A controller that takes millimetres for inches turns 1 mm into 25.4 mm and 10 mm/min into 254 mm/min: about 4 mm in a second for 6 s, which a member sees and can stop; the rest of the test begins only after all three short moves. The room is measured with a ruler, because a travel that was typed wrong would give a wrong starting place. Z stands still for 20 s before and after its 10 mm move, to be measured. The 0.3 mm suit a caliper, which reads a tenth of a millimetre; a ruler reads about half of one, so that a second test may be needed. The 1 mm, 5 s, 20 s and 0.3 mm are assumed. The files state their units themselves, so that other units in the profile seldom change where a machine goes; the steps per millimetre in its controller do.
+**As built.** Nothing long moves before somebody has judged a short move by eye and pressed resume. In the least free room that the heading accepts (30 mm each way, 30 mm up, 5 mm down) a machine stays inside until the first stop when it goes up to 30 times too far, and until the second stop up to 6 times; an axis that is not more than 6 mm from the zero there is at most 1.2 times too far, and stays inside to the end. In the room that the heading recommends, 2.4 times too far along X and Y and 1.8 times along Z stay inside even when nobody stops the machine. A Z that runs backwards goes down 1 mm before the first stop, and 5 mm before the second. A ruler reads to about half a millimetre, so Z is measured over 20 mm and a smaller difference is not corrected. A reading that is off by more can still correct a right axis or confirm a wrong one. The 1 mm, 4 mm, 5 s, 60 mm/min and 0.5 mm are assumed. The files state their units themselves, so that other units in the profile seldom change where a machine goes; the steps per millimetre in its controller do. The warning of others takes only the confirmation away: the corrected values are not proved yet, and stay with the member until a good test.
 
```
