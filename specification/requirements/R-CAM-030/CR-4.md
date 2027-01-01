---
id: R-CAM-030.CR-4
target: R-CAM-030
kind: correction
version: pending
date: 2026-12-31
issue: 97
summary: "as built (#97): 30 mm free in every direction and 60 mm of travel in Z, paper under the pen at the third stop, a failed test of a shared machine also stops the own versions of other members"
from: 3b859299dbd4
to: 0928b174a70f
---

## Clauses

@ C2 edit
~ A-CAM-3 MUST refuse to write the test while any travel, feed or unit is missing, or when the travel is too small for it (60 mm in [-X-]{+X, Y+} and [-Y, 35 mm in -]Z).
@ C11 edit
~ A-CAM-3 and A-UI-1 MUST state, in the test's heading and in the wizard, the free room to measure around the [-zero,-]{+zero from the tip of the pen that draws the square, at least 30 mm in every direction,+} all moves and stops of the file in the order of the file, that the member takes the hands away before resuming, and that the member stops it when one goes the wrong way, goes much farther, does not stand still after the first millimetre, or moves on by itself at a stop; and that the test ends when one axis is more than 6 mm from the zero at the second stop. {+They MUST say that the paper comes under the pen only at the third stop, 15 mm below its tip and only when Z went up 20 mm, and that the square is measured only after the end of the file. +}The heading MUST state the units.
@ C13 edit
~ A-PROF-1 MUST, when a test of a machine from the space library is reported as bad, take the confirmation from the machine in the space library too, as a new version with who, when and what was wrong, without changing its other values and with the version before kept; MUST NOT do so when somebody has changed that machine since; {+MUST count that failure for the version that another member has of the same machine too, whatever its values, until a test that the member saves after HackCAD knew of the failure confirms it; +}and MUST tell the member [-whether-]{+who reported it for whom+} the [-others-]{+machine+} [-are-]{+is+} [-warned,-]{+stopped+} and [-if-]{+who+} [-not,-]{+still+} [-why.-]{+has to be told, or why nobody is warned.+}

## Files

```diff
--- a/TC-1.md
+++ b/TC-1.md
@@ -8,3 +8,3 @@
 
-**Given** a profile with 300 x 180 x 45 mm travel and 1000 mm/min.
+**Given** a profile with 300 x 180 x 75 mm travel and 1000 mm/min.
 
--- a/TC-2.md
+++ b/TC-2.md
@@ -8,3 +8,3 @@
 
-**Given** profiles without travel Z, without units, with 40 mm of X travel, and one that lacks only the bit-change block.
+**Given** profiles without travel Z, without units, with 40 mm of X travel, with 59.9 mm of Z travel, and one that lacks only the bit-change block.
 
@@ -12,2 +12,2 @@
 
-**Then** the first three are refused with the reason; the fourth is written, and posting a job to it is still refused.
+**Then** the first four are refused with the reason; the last is written, and posting a job to it is still refused.
--- a/TC-6.md
+++ b/TC-6.md
@@ -8,4 +8,4 @@
 
-**Given** simulated machines whose axes go up to 30 times too far, take millimetres for inches, or run backwards, Z included.
+**Given** simulated machines whose axes go up to 30 times too far, take millimetres for inches, or run backwards, Z included, also both at once.
 **When** the test file runs on them, up to the stop at which the heading tells the member to end the test.
-**Then** they stay within the least free room of the heading: up to 30 times too far until the first stop, up to 6 times until the second, and up to 1.2 times to the end. A file that lacks a stop, a wait or a slow move, or that moves between a stop and its resume, is refused. Heading and wizard tell the moves in the order of the file.
+**Then** they stay within the least free room of the heading: up to 30 times too far until the first stop, up to 6 times until the second, and up to 1.2 times to the end, forwards and backwards. Where both are wrong they stay in it until the first wait ends. A file that lacks a stop, a wait or a slow move, or that moves between a stop and its resume, is refused. Heading and wizard tell the moves in the order of the file, the paper under the pen at the third stop, and the measuring after the end.
--- a/TC-9.md
+++ b/TC-9.md
@@ -6,4 +6,4 @@
 **Runner.** GoogleTest (core)
-**Given** a machine in the space library with a confirmed test, and a member who tests it again.
+**Given** a machine in the space library with a confirmed test, and a member who tests it again, and others who have own versions of it, with the same and with other values.
 **When** the member reports that X went the wrong way; and once more after somebody else has shared another version.
-**Then** the first time the machine in the space library is Not ready for everybody, with a new version that names the member and what was wrong, and its other values are unchanged. The second time the version of the other stays as it is, and the member reads that the others are not warned.
+**Then** the first time the machine in the space library is Not ready for everybody, with a new version that names the member and what was wrong, and its other values are unchanged. The versions of the others are Not ready with the same reason, also after the space has a repaired version and after a good report on a test file from before, until a new test of their own confirms them. The second time the version of the other stays as it is, and the member reads that the others are not warned.
--- a/prose.md
+++ b/prose.md
@@ -3,3 +3,3 @@
 - The G-code post must write a test that goes up, right and back by 1 mm each, slowly and with a wait after each, then by 4 mm each at 60 mm/min or less, then up by 20 mm, and stops (M0) after each of these three parts. Then it draws a 50 mm square and a 50 mm circle 10 mm above zero. No point is below zero, the spindle is not started, no bit is changed, and the feed is at most 500 mm/min or the machine's maximum if that is lower. The file is read back, and refused when a stop, a wait or a slow move is missing.
-- The G-code post must refuse to write the test while any travel, feed or unit is missing, or when the travel is too small for it (60 mm in X and Y, 35 mm in Z).
+- The G-code post must refuse to write the test while any travel, feed or unit is missing, or when the travel is too small for it (60 mm in X, Y and Z).
 - The G-code post must be able to write the test for a profile whose only missing parts are the bit-change block and the air-cut confirmation, because the test uses neither.
@@ -10,5 +10,5 @@
 - The G-code post must give every test a number, in the file's name and its first line. The member is asked for the number in the first line of the file on the controller, and the profile store must refuse a report on any other test than the last. A later bad test must take a confirmation back, also for a machine that comes with HackCAD.
-- The heading of the test and the wizard must tell the free room to measure around the zero, all moves and stops in the order of the file, and when to stop. The heading states the units.
+- The heading of the test and the wizard must tell the free room to measure around the zero, all moves and stops in the order of the file, and when to stop. At least 30 mm must be free in every direction. They say that the paper comes under the pen only at the third stop, and that the square is measured only after the end of the file. The heading states the units.
 - The heading of every job file, the post dialog, the question before cutting for real and the setup sheet must say that no air-cut test confirms the machine, as long as none does, and that a test was saved and never reported.
-- When a shared machine fails a test, the profile store must take the confirmation from the machine in the space library too, as a new version with who, when and what was wrong. It must not do so when somebody has changed that machine since. The member is told whether the others are warned.
+- When a shared machine fails a test, the profile store must take the confirmation from the machine in the space library too, as a new version with who, when and what was wrong. It must not do so when somebody has changed that machine since. The failure counts for the version that another member has of the same machine too, until a new test of that member confirms it. The member who reported it is told for whom the machine is stopped and who still has to be told.
 - When a bad result cannot be saved, the machine must count as not ready until HackCAD is closed or the result is saved, and the member is told.
@@ -17,3 +17,3 @@
 
-**As built.** Nothing long moves before somebody has judged a short move by eye and pressed resume. In the least free room that the heading accepts (30 mm each way, 30 mm up, 5 mm down) a machine stays inside until the first stop when it goes up to 30 times too far, and until the second stop up to 6 times; an axis that is not more than 6 mm from the zero there is at most 1.2 times too far, and stays inside to the end. In the room that the heading recommends, 2.4 times too far along X and Y and 1.8 times along Z stay inside even when nobody stops the machine. A Z that runs backwards goes down 1 mm before the first stop, and 5 mm before the second. A ruler reads to about half a millimetre, so Z is measured over 20 mm and a smaller difference is not corrected. A reading that is off by more can still correct a right axis or confirm a wrong one. The 1 mm, 4 mm, 5 s, 60 mm/min and 0.5 mm are assumed. The files state their units themselves, so that other units in the profile seldom change where a machine goes; the steps per millimetre in its controller do. The warning of others takes only the confirmation away: the corrected values are not proved yet, and stay with the member until a good test.
+**As built.** Nothing long moves before somebody has judged a short move by eye and pressed resume. In the least free room that the heading accepts (30 mm in every direction) a machine stays inside until the first stop when it goes up to 30 times too far, and until the second stop up to 6 times, also when Z runs backwards; an axis that is not more than 6 mm from the zero there is at most 1.2 times too far, and stays inside to the end. In the room that the heading recommends, 2.4 times too far along X and Y and 1.8 times along Z stay inside even when nobody stops the machine. A Z that runs backwards on a controller that also takes millimetres for inches goes down 25.4 mm in the first 6 seconds, and then stands still for 5 seconds. That is why 30 mm must be free below too, and why a machine with less than 60 mm of travel in Z gets no test. A ruler reads to about half a millimetre, so Z is measured over 20 mm and a smaller difference is not corrected. A reading that is off by more can still correct a right axis or confirm a wrong one. The 1 mm, 4 mm, 5 s, 60 mm/min and 0.5 mm are assumed. The files state their units themselves, so that other units in the profile seldom change where a machine goes; the steps per millimetre in its controller do. The warning of others takes only the confirmation away: the corrected values are not proved yet, and stay with the member until a good test. The failure of somebody else is known by its version in the space: it stops every version of a member that is older, also after the space has a repaired one, because the repair says nothing of that version. A test that was saved before is no answer to it. A member whose space library cannot be reached does not learn of it, and a machine that somebody made from the shared one under another name is not stopped; the member who reported the failure is asked to tell them.
 
```
