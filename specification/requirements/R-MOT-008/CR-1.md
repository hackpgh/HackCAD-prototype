---
id: R-MOT-008.CR-1
target: R-MOT-008
kind: correction
version: pending
date: 2027-01-01
issue: "#111"
summary: "As built (#111): a study is stored as what was asked and never with its result, the earlier curve is that of the last run that differs, parts that a joint or a gear, rack or screw link connects are not compared, overlaps from before the movement are listed and not followed, and a switch without a stated travel or without a cap over it is not checked"
from: fed3bf91f979
to: b4845c9f18cd
---

## Clauses

@ C4 edit
~ A-MOT-1 MUST store studies with the [-project.-]{+project as what was asked, without their results.+}
@ C7 edit
~ A-MOT-1 MUST show the [-earlier-]{+curve+} [-curve-]{+of the last run that differs+} in a dashed line beside the new [-one.-]{+one, until the project is closed.+}

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -5,4 +5,4 @@
 - The app window must move the model to the scrubber's moment within 33 ms, and the plot's cursor with it, in both directions.
-- The motion engine must store studies with the project, and must mark a result out of date when a parameter, a joint or a part that it depends on changes.
-- The motion engine must run the study again on request, and must show the earlier curve in a dashed line beside the new one.
+- The motion engine must store studies with the project as what was asked, without their results, and must mark a result out of date when a parameter, a joint or a part that it depends on changes.
+- The motion engine must run the study again on request, and must show the curve of the last run that differs in a dashed line beside the new one, until the project is closed.
 - The motion engine must stop at the last valid position and report the joint value when the mechanism cannot go on, and must not draw a curve past that position.
@@ -11,3 +11,3 @@
 
-**Rationale.** The values are the toaster's (SRC-24#p18) and follow from the geometry: 42.6 and 51.0 degrees. The steps in time match the collision check of SRC-27#p22. The 2 degrees and 33 ms are assumed.
+**Rationale.** A result is never stored, so a project that is opened again cannot show one that is out of date as if it were true. The values are the toaster's (SRC-24#p18) and follow from the geometry: 42.6 and 51.0 degrees. The steps in time match the collision check of SRC-27#p22. The 2 degrees and 33 ms are assumed.
 
```
