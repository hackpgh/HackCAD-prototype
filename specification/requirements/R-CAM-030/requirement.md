---
id: R-CAM-030
title: Air-cut test and corrections
status: active
version: pending
rev: 5
page: REQ.CAM
slot: reqs
order: 30
source: [F-CAM-6.AC1, F-CAM-6.AC2, F-CAM-6.AC3, F-CAM-6.C2, F-CAM-6.C3]
constrained_by: [A-CAM-3, A-PROF-1]
design: [DLG-CAM-04.E8, DLG-CAM-04.E9, DLG-CAM-04.S2, DLG-CAM-04.S3]
requires: [R-CAM-029, R-CAM-024]
hash: af349e635221
refs: [A-CAM-3, A-PROF-1, A-UI-1]
pins: [specification@0.21.4]
---

C1: A-CAM-3 MUST write a test that moves in this order: up, right and back by 1 mm each, single and slow, each followed by a wait, and a stop (M0); up, right and back by 4 mm each at no more than 60 mm/min, and a stop; up by 20 mm, and a stop; then over the front-left corner, down by 15 mm, a 50 mm square, a 50 mm circle and up by 15 mm, with the square and the circle 10 mm above zero, no point below zero, no spindle start, no bit change, and a feed of at most 500 mm/min or the machine's maximum if that is lower.
C2: A-CAM-3 MUST refuse to write the test while any travel, feed or unit is missing, or when the travel is too small for it (60 mm in X, Y and Z).
C3: A-CAM-3 MUST be able to write the test for a profile whose only missing parts are the bit-change block and the air-cut confirmation, because the test uses neither.
C4: A-PROF-1 MUST reverse an axis that the member reports as moving the wrong way.
C5: A-PROF-1 MUST correct the scale of X, Y and Z by intended length / measured length when the difference is more than 0.5 mm, which is what a ruler can tell, and 5% or less.
C6: A-PROF-1 MUST refuse to correct a larger difference, sending the member back to the units and naming the steps per millimetre in the controller as the usual cause; a test that was stopped because the machine went much too far MUST be reportable without lengths, with the same result.
C7: A-PROF-1 MUST record the air cut as confirmed only when every axis moved the right way, both sides measure 50 mm within 0.5 mm, the Z movement between the second and the third stop measures 20 mm within 0.5 mm, and the circle was round, all in the same test, which is the one saved last and after the last correction; and MUST say what the error that can remain means in a deep cut.
C8: A-PROF-1 MUST require a new test after any change to travel, units, axis directions, scales or the start block.
C9: A-CAM-3 MUST give every test of a machine a number that no earlier test of it had, in the file's name and in its first line, A-UI-1 MUST ask for the number in the first line of the file on the controller, and A-PROF-1 MUST refuse a report with another number than that of the test saved last.
C10: A-PROF-1 MUST take a confirmation back when a later test is reported as bad, also for a machine that comes with HackCAD.
C11: A-CAM-3 and A-UI-1 MUST state, in the test's heading and in the wizard, the free room to measure around the zero from the tip of the pen that draws the square, at least 30 mm in every direction, all moves and stops of the file in the order of the file, that the member takes the hands away before resuming, and that the member stops it when one goes the wrong way, goes much farther, does not stand still after the first millimetre, or moves on by itself at a stop; and that the test ends when one axis is more than 6 mm from the zero at the second stop. They MUST say that the paper comes under the pen only at the third stop, 15 mm below its tip and only when Z went up 20 mm, and that the square is measured only after the end of the file. The heading MUST state the units.
C12: A-CAM-3 and A-UI-1 MUST say in the heading of every file of a job, when posting, before the first cut for real, and on the setup sheet that no air-cut test confirms the machine, as long as none does, and that a test was saved and never reported, as long as that is so.
C13: A-PROF-1 MUST, when a test of a machine from the space library is reported as bad, take the confirmation from the machine in the space library too, as a new version with who, when and what was wrong, without changing its other values and with the version before kept; MUST NOT do so when somebody has changed that machine since; MUST count that failure for the version that another member has of the same machine too, whatever its values, until a test that the member saves after HackCAD knew of the failure confirms it; and MUST tell the member who reported it for whom the machine is stopped and who still has to be told, or why nobody is warned.
C14: A-PROF-1 MUST, when a bad result cannot be saved, count the machine as not ready until HackCAD is closed or the result is saved, and say so.
C15: A-CAM-3 MUST read every test file back before it is saved, and refuse one in which a stop, a wait or a slow move of the beginning is missing or something moves between a stop and its resume.
V1: A machine with X reversed passes on the second test, and its circle still runs in the right direction.
