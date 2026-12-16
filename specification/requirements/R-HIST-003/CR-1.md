---
id: R-HIST-003.CR-1
target: R-HIST-003
kind: correction
version: 0.10.11
date: 2026-12-16
issue: "#27"
summary: "as built (#27): a worker thread rebuilds only what changed and keeps the last good model"
from: 887ddf5faa60
to: 6f42a031669e
---

## Clauses

@ C4 edit
~ A-EVAL-1 MUST set a step with an error to failed and every later step of the same [-part-]{+body+} that is not suppressed to not built, without evaluating them.
@ C5 edit
~ A-EVAL-1 MUST evaluate [-parts-]{+bodies+} that do not use the failed [-part-]{+body+} as usual, and keep the last good [-input-]{+shape+} [-for-]{+of+} [-parts-]{+bodies+} that do, marking them as not up to date.
@ C6 edit
~ A-EVAL-1 MUST keep the last shape of the [-part-]{+body+} that was built to the end, and supply it for display while any step is failed.
@ C7 edit
~ A-EVAL-1 MUST report a [-part-]{+body+} with a failed step as not up to date, naming the first failed step, to every reader of its shape.
@ C9 edit
~ A-UI-1 MUST show the banner "Showing the last good model" while {+a body of +}the [-part on screen-]{+project+} is not up to [-date.-]{+date and has a last good shape.+}
@ C10 insert after C9
+ A-UI-1 MUST show with the failed step its reason and what a member can do about it, in plain words.
@ C11 insert after C10
+ A-EVAL-1 MUST report the tolerance with which a step was built when it is not the standard one.

## Files

```diff
--- a/TC-1.md
+++ b/TC-1.md
@@ -6,5 +6,5 @@
 
-GoogleTest with a kernel adapter that returns an error on request.
+GoogleTest `eval.a_failed_step_keeps_the_last_good_shape`, with steps that fail on request, and `eval.every_fault_becomes_a_failure`.
 
-**Given** a part with ten steps, built to the end with volume V0.
+**Given** a body with ten steps, built to the end with volume V0.
 
--- a/TC-2.md
+++ b/TC-2.md
@@ -3,11 +3,11 @@
 title: Tolerance retries
-verifies: [C3]
+verifies: [C3, C11]
 ---
 
-GoogleTest.
+GoogleTest `eval.tries_a_wider_tolerance`.
 
-**Given** a kernel adapter that fails a boolean at the standard tolerance and at 1e-5 mm and succeeds at 1e-4 mm.
+**Given** an operation that fails at the standard tolerance and at 1e-5 mm and succeeds at 1e-4 mm.
 
-**When** a join step is evaluated.
+**When** it runs through the retry that join, cut and intersect use, and a step reports that tolerance.
 
-**Then** three attempts are made, the step is built, and the log names the tolerance used.
+**Then** three attempts are made, the step is built, and its report names 1e-4 mm. An empty result is not tried again.
--- a/TC-3.md
+++ b/TC-3.md
@@ -2,3 +2,3 @@
 id: TC-3
-title: Other parts and readers
+title: Other bodies and readers
 verifies: [C5, C7]
@@ -6,8 +6,8 @@
 
-GoogleTest.
+GoogleTest `eval.a_failure_stays_with_those_that_need_it` and `hc_rebuild.a_failure_is_told_with_the_last_good_shape`.
 
-**Given** parts A, B and C; C contains a socket made from A; a step of A fails.
+**Given** bodies A, B and C; C contains a socket made from A; a step of A fails.
 
-**When** the document is evaluated after edits to A and B.
+**When** all are evaluated after edits to A and B.
 
-**Then** B is built with its new value. C keeps its last good shape and is marked not up to date. Asking for the shape of A for export returns the flag and the name of the failed step.
+**Then** B is built with its new value. C keeps its last good shape and is marked not up to date. The results and the view `rebuild` of the C interface give the flag and the name of the failed step.
--- a/TC-4.md
+++ b/TC-4.md
@@ -3,11 +3,11 @@
 title: Banner
-verifies: [C9]
+verifies: [C9, C10]
 ---
 
-Qt Test.
+Qt Test `rebuild_test.theBannerComesAndGoes` and `viewport_rebuild_test.theLastGoodModelStays`. A negative height stands in for a fillet that is too large until fillets exist.
 
-**Given** a box with a 3 mm wall and Fillet 2 of 1 mm.
+**Given** Extrude 1, whose height is the parameter `height` = 10 mm.
 
-**When** the radius is set to 50 mm and then back to 1 mm.
+**When** the parameter is set to -5 mm and then back to 10 mm.
 
-**Then** the banner "Showing the last good model · Fillet 2 needs attention" appears after the first change, the model is still drawn, and the banner disappears after the second.
+**Then** the banner "Showing the last good model · Extrude 1 needs attention" appears after the first change with the reason and what to do, the model is still drawn, and the banner disappears after the second.
--- a/prose.md
+++ b/prose.md
@@ -1,4 +1,4 @@
-**Requirement.** Each step is in one of five states: built; check (built, but a face or edge was matched by likeness); failed; not built, because an earlier step failed; or suppressed. Any exception from the kernel, and any result that is empty or not a valid closed solid, becomes an error with a code, the measured values and the faces or edges involved. Before giving up, booleans, fillets and shells are tried again with a tolerance of 1e-5 mm and then 1e-4 mm (assumed). A failed step stops its own part only: later steps of that part are marked not built and are not attempted, and other parts carry on. A part that uses the failed part keeps its last good input and is marked as not up to date. The screen keeps the last model that was built to the end, with the banner "Showing the last good model". Everything that reads the part, such as an exporter, is told that it is not up to date and which step failed. A failure never changes the document.
+**Requirement.** Each step is in one of five states: built; check (built, but a face or edge was matched by likeness); failed; not built, because an earlier step failed; or suppressed. Any exception from the kernel, and any result that is empty or not a valid closed solid, becomes an error with a code, the measured values and the faces or edges involved. Before giving up, booleans, fillets and shells are tried again with a tolerance of 1e-5 mm and then 1e-4 mm (assumed). A failed step stops its own body only: later steps of that body are marked not built and are not attempted, and other bodies carry on, also those of the same part. A body that uses the failed one keeps its last good shape and is marked as not up to date. The screen keeps the last model that was built to the end, with the banner "Showing the last good model", which names the first failed step, its reason and what to do. A body that never had a shape cannot be shown, so the banner then says only which step needs attention. Everything that reads the body, such as an exporter, is told that it is not up to date and which step failed. A failure never changes the document.
 
-**Rationale.** The sources ask for kernel errors to be caught per step and for the model to stay usable (SRC-15#p57, SRC-15#p61, SRC-16#p14). The "not up to date" flag matters because an old shape on screen must not be exported or milled as if it were the current one. A crash inside the kernel that cannot be caught is handled by replaying the command log after a restart (F-APP-2).
+**Rationale.** The sources ask for kernel errors to be caught per step and for the model to stay usable (SRC-15#p57, SRC-15#p61, SRC-16#p14). The "not up to date" flag matters because an old shape on screen must not be exported or milled as if it were the current one. Every exception is caught, also of HackCAD's own code and when memory runs out. A crash inside the kernel that raises none, such as a wild pointer or a full stack, ends the app and is handled by replaying the command log after a restart (F-APP-2).
 
```
