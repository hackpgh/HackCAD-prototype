---
id: R-HIST-002.CR-1
target: R-HIST-002
kind: correction
version: 0.10.11
date: 2026-12-16
issue: "#27"
summary: "as built (#27): a worker thread rebuilds only what changed and keeps the last good model"
from: 64f870b61691
to: dcbcc6625c5b
---

## Clauses

@ C7 insert after C6
+ A-API-1 MUST keep the shapes, meshes and measures that it gives a caller unchanged until the caller fetches the events or waits for the rebuild.
@ C8 insert after C7
+ A-API-1 MUST refuse, with a status of its own and without changing anything, a command that names a face or an edge of a body when the rebuild takes longer than 100 ms more or when the body has another shape than the one the caller took over last.
@ C9 insert after C8
+ A-API-1 MUST refuse in the same way, without waiting, a view of a face or an edge to sketch on or to project.
@ C10 insert after C9
+ A-API-1 MUST offer a function that waits for the rebuild up to a given time, for callers without a window.
@ C11 insert after C10
+ A-UI-1 MUST save, undo, switch workspaces and close a project or the window while a job runs; a save writes the document as it is at that moment.
@ C12 insert after C11
+ A-EVAL-1 MUST NOT start a job for an edit that changes no step.

## Files

```diff
--- a/TC-1.md
+++ b/TC-1.md
@@ -6,8 +6,8 @@
 
-GoogleTest.
+GoogleTest `eval_worker.fifty_quick_edits_give_one_result` and `eval_worker.an_outdated_result_is_dropped`.
 
-**Given** a part of 20 steps where each step is padded to take 20 ms.
+**Given** a body of 20 steps whose first step is held by the test.
 
-**When** the first dimension is changed 50 times at 10 ms intervals, from 10.1 to 15.0 mm.
+**When** its first dimension is changed 50 times, from 10.1 to 15.0 mm, and the step is then let go.
 
-**Then** each request returns in under 5 ms, only one rebuild is published, its first dimension is 15.0 mm, and all earlier jobs are reported as cancelled.
+**Then** every request returns while the step is held, only one rebuild is published, its first dimension is 15.0 mm, and all earlier jobs are reported as cancelled. A job that ended but was not taken over before the next edit is dropped as well.
--- a/TC-2.md
+++ b/TC-2.md
@@ -6,8 +6,8 @@
 
-GoogleTest, C interface contract test.
+GoogleTest `hc_rebuild.events_carry_the_job_and_the_revision`, through the C interface.
 
-**Given** a document at revision 7 with three steps.
+**Given** a document at revision 7 with three extrudes.
 
-**When** one edit is made.
+**When** a parameter that all three use is changed.
 
-**Then** the events are started, step 1 to step 3 finished, and ended, all with the same job number and revision 8.
+**Then** the events are started, three steps finished, and ended, all with the same job number and revision 8.
--- a/TC-3.md
+++ b/TC-3.md
@@ -6,7 +6,7 @@
 
-Qt Test.
+Qt Test `viewport_rebuild_test`.
 
-**Given** the part of TC-1 is shown.
+**Given** a body is shown.
 
-**When** one edit is made and the viewport is inspected 50 ms later.
+**When** one edit is made and its rebuild is held by the test.
 
--- /dev/null
+++ b/TC-4.md
@@ -0,0 +1,13 @@
+---
+id: TC-4
+title: Who waits and who is refused
+verifies: [C7, C8, C9, C10, C12]
+---
+
+GoogleTest `hc_rebuild.nothing_waits_for_it`, `hc_rebuild.shapes_change_only_when_the_caller_asks`, `hc_rebuild.a_face_of_a_replaced_body_is_refused`, `eval_worker.an_outdated_result_is_dropped` and `eval_plan.holds_what_shapes_depend_on`.
+
+**Given** a document whose rebuild is held by the test.
+
+**When** an edit, undo, save, a sketch on a face, a projection and a wait of a few ms are asked for; then the rebuild is let go and ends, and a face of the old shape is named before the events are fetched.
+
+**Then** the edit, undo and save succeed; the others give the status "busy" and change nothing. The mesh is the old one until the events are fetched, and naming the face is refused until then. Afterwards everything succeeds. An edit that changes no step brings no event of a rebuild.
--- /dev/null
+++ b/TC-5.md
@@ -0,0 +1,13 @@
+---
+id: TC-5
+title: The window during a rebuild
+verifies: [C11]
+---
+
+Qt Test `rebuild_test`; `hc_rebuild.closing_during_it_is_clean` does the same without a window.
+
+**Given** a window whose rebuild is held by the test.
+
+**When** the project is saved, another one is opened, or the window or the program is closed.
+
+**Then** the saved file holds the newest change, the other project shows only its own bodies, and everything ends without a message and without a thread left behind.
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,6 @@
-**Requirement.** Rebuilding never runs on the thread that calls the core, so the window stays responsive. When a newer edit arrives, the running job for that document is stopped: before its next step, or within 100 ms if a step is in progress and the kernel allows it (assumed); a long kernel call finishes first, and its result is thrown away. Steps that were already finished stay in the cache. The shell is told when a job starts, when each step is done, and when the job ends or is cancelled, always with the job number and the document revision. A rebuild is published as a whole: the shell shows the old model until the complete new one is ready.
+**Requirement.** Rebuilding never runs on the thread that calls the core, so the window stays responsive. When a newer edit arrives, the running job for that document is stopped before its next step. The kernel cannot be interrupted, so a step in progress finishes first, however long it takes, and only then the newer job starts; what the outdated step made goes to the cache and nowhere else. Steps that were already finished stay in the cache. The shell is told when a job starts, when each step is done, and when the job ends or is cancelled, always with the job number and the document revision. A rebuild is published as a whole: the shell shows the old model until the complete new one is ready. An edit that changes no step, such as the name of a part or a sketch that nothing uses, starts no job.
+
+The results change only when the caller fetches the events or waits, so the numbers of faces and edges never change behind its back. A command that names a face or an edge, such as a sketch on a face or a projected edge, needs the bodies as they are now. It waits at most 100 ms for them (assumed) and is then refused with "The model is still being rebuilt. Try again when that is done."; it is also refused when the body has been replaced since the caller looked. Scripts, the command line and tests wait with one function.
+
+Saving, undoing, switching workspaces and closing need no rebuild. A save writes the document, which is complete at every moment. Closing the app waits for the step in progress, because a thread inside the kernel cannot be ended safely.
 
@@ -4,2 +8,2 @@
 
-**Verification.** A test sends 50 edits in quick succession and looks at the events and the published models.
+**Verification.** A test sends 50 edits in quick succession and looks at the events and the published models. Steps are held by the test, not by a clock, so that slow machines give the same result.
```
