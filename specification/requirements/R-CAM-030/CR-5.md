---
id: R-CAM-030.CR-5
target: R-CAM-030
kind: correction
version: pending
date: 2026-12-31
issue: 97
summary: "as built (#97): the manual test on the machine uses the pen, the paper at the third stop and the free room"
from: 0928b174a70f
to: af349e635221
---

## Clauses

(none)

## Files

```diff
--- a/TC-M1.md
+++ b/TC-M1.md
@@ -8,5 +8,5 @@
 
-**Given** the Shapeoko, set up in the wizard as a new machine with measured travel, no bit fitted, and a second person at the emergency stop.
+**Given** the Shapeoko, set up in the wizard as a new machine with measured travel, no bit fitted, a pen in its place, at least 30 mm free in every direction from its tip, and a second person at the emergency stop.
 
-**When** the test is saved and run.
+**When** the test is saved and run, with a board and paper laid under the pen at the third stop and the square measured after the end of the file.
 
--- a/prose.md
+++ b/prose.md
@@ -17,3 +17,3 @@
 
-**As built.** Nothing long moves before somebody has judged a short move by eye and pressed resume. In the least free room that the heading accepts (30 mm in every direction) a machine stays inside until the first stop when it goes up to 30 times too far, and until the second stop up to 6 times, also when Z runs backwards; an axis that is not more than 6 mm from the zero there is at most 1.2 times too far, and stays inside to the end. In the room that the heading recommends, 2.4 times too far along X and Y and 1.8 times along Z stay inside even when nobody stops the machine. A Z that runs backwards on a controller that also takes millimetres for inches goes down 25.4 mm in the first 6 seconds, and then stands still for 5 seconds. That is why 30 mm must be free below too, and why a machine with less than 60 mm of travel in Z gets no test. A ruler reads to about half a millimetre, so Z is measured over 20 mm and a smaller difference is not corrected. A reading that is off by more can still correct a right axis or confirm a wrong one. The 1 mm, 4 mm, 5 s, 60 mm/min and 0.5 mm are assumed. The files state their units themselves, so that other units in the profile seldom change where a machine goes; the steps per millimetre in its controller do. The warning of others takes only the confirmation away: the corrected values are not proved yet, and stay with the member until a good test. The failure of somebody else is known by its version in the space: it stops every version of a member that is older, also after the space has a repaired one, because the repair says nothing of that version. A test that was saved before is no answer to it. A member whose space library cannot be reached does not learn of it, and a machine that somebody made from the shared one under another name is not stopped; the member who reported the failure is asked to tell them.
+**As built.** Nothing long moves before somebody has judged a short move by eye and pressed resume. In the least free room that the heading accepts (30 mm in every direction) a machine stays inside until the first stop when it goes up to 30 times too far, and until the second stop up to 6 times, also when Z runs backwards; an axis that is not more than 6 mm from the zero there is at most 1.2 times too far, and stays inside to the end. In the room that the heading recommends, 2.4 times too far along X and Y and 1.8 times along Z stay inside even when nobody stops the machine. A Z that runs backwards on a controller that also takes millimetres for inches goes down 25.4 mm with the first move, in 6 seconds or more, and then stands still for 5 seconds. That is why 30 mm must be free below too, and why a machine with less than 60 mm of travel in Z gets no test. A ruler reads to about half a millimetre, so Z is measured over 20 mm and a smaller difference is not corrected. A reading that is off by more can still correct a right axis or confirm a wrong one. The 1 mm, 4 mm, 5 s, 60 mm/min and 0.5 mm are assumed. The files state their units themselves, so that other units in the profile seldom change where a machine goes; the steps per millimetre in its controller do. The warning of others takes only the confirmation away: the corrected values are not proved yet, and stay with the member until a good test. The failure of somebody else is known by its version in the space: it stops every version of a member that is older, also after the space has a repaired one, because the repair says nothing of that version. A test that was saved before is no answer to it. A member whose space library cannot be reached does not learn of it, and a machine that somebody made from the shared one under another name is not stopped; the member who reported the failure is asked to tell them.
 
```
