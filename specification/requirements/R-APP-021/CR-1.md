---
id: R-APP-021.CR-1
target: R-APP-021
kind: revision
version: pending
date: 2026-12-30
issue: "#139"
summary: "Tutorials as built: one action at a time with a ring and an arrow, the way back from elsewhere, continue or start again; tests play the built-in tutorials (#139)"
from: 3e56767d51d0
to: 65e119f163b0
---

## Clauses

(none)

## Files

```diff
--- a/TC-2.md
+++ b/TC-2.md
@@ -8,3 +8,3 @@
 
-**Given** the test tutorial at step 2, with the properties panel collapsed and the Drawing tab open.
+**Given** the built-in phone stand at step 2, with the properties panel collapsed and the Drawing tab open.
 **When** the step is shown; then the member deletes the sketch.
--- a/TC-3.md
+++ b/TC-3.md
@@ -8,4 +8,4 @@
 
-**Given** the test tutorial.
-**When** all three steps are skipped in one run and done by hand in another; and in a third run the member leaves at step 2, restarts the app and clicks "Continue".
+**Given** the four built-in tutorials.
+**When** all steps are skipped in one run and done by hand in another; and in a third run of the phone stand the member leaves at step 2, restarts the app and clicks "Continue".
 **Then** the first two models are equal in volume and feature list; the third run continues at step 2 with the rectangle present.
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,2 @@
-**Requirement.** A tutorial is a data file. Each step has its text, a reason, the control to point at, and a condition on the model that decides when it is done. A step is ticked when the condition holds, no matter which way the member got there, and unticked if an undo makes it false. The control is ringed in the real window, and a hidden panel or tab is opened first. No tool is locked. If the member has done something that prevents the step, the app offers to undo to the last finished step. "Skip step" does the step for them. A tutorial that is left can be continued at the same step. A faulty tutorial file is refused with the number of the faulty step.
+**Requirement.** A tutorial is a data file. Each step has its text, a reason, the control to point at, and a condition on the model that decides when it is done. A step is ticked when the condition holds, no matter which way the member got there, and unticked if an undo makes it false. Each step has short actions, one at a time, and the control of the action is ringed in the real window, with an arrow beside it; a hidden panel or tab is opened first. No tool is locked. If the member has done something that prevents the step, the app offers to undo to the last finished step. "Skip step" does the step for them. A tutorial that is left can be continued at the same step, as long as its project file is there; otherwise it begins anew. A faulty tutorial file is refused with the number of the faulty step.
 
```
