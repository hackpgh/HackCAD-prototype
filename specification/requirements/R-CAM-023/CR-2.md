---
id: R-CAM-023.CR-2
target: R-CAM-023
kind: correction
version: pending
date: 2026-12-31
issue: "#96"
summary: "as built (#96): the whole job is posted from the moves that were simulated, further reasons to refuse, two kinds of controller with only commands they know, a tap only with a reversing spindle, and what is not confirmed about a stop"
from: a9420f0b4fb2
to: 4d324dc55d8b
---

## Clauses

(none)

## Files

```diff
--- a/TC-2.md
+++ b/TC-2.md
@@ -10,3 +10,3 @@
 
-**When** setup A alone is posted.
+**When** it is posted; the files of a job are always made for all its setups.
 
--- a/TC-4.md
+++ b/TC-4.md
@@ -8,3 +8,3 @@
 
-**Given** copies of a clean job with: no tool, "needs a bit", an empty path, feed 0, feed NaN, plunge -100, and a feed within limits whose profile maximum was lowered afterwards.
+**Given** copies of a clean job with: no tool, "needs a bit", an empty path, feed 0, feed NaN, plunge -100, and a clean, simulated job whose machine was given a lower maximum feed afterwards.
 
@@ -12,2 +12,2 @@
 
-**Then** each is refused, and the operation and the value are named.
+**Then** each is refused, and the operation and what is wrong with it are named; the last one is refused because it changed after it was simulated, and after a new simulation no feed in the file is above the new maximum.
--- a/TC-6.md
+++ b/TC-6.md
@@ -8,3 +8,3 @@
 
-**Given** a job with three different reasons, and a write-protected marker file in the folder.
+**Given** a job that nobody simulated, whose grip nobody confirmed, on a machine without its Z travel, and a write-protected marker file in the folder.
 
--- a/TC-7.md
+++ b/TC-7.md
@@ -8,3 +8,3 @@
 
-**Given** the job of TC-6.
+**Given** a job whose pocket has no bit, on a machine without its Z travel, that nobody simulated.
 
--- a/prose.md
+++ b/prose.md
@@ -15,2 +15,4 @@
 
+**As built.** A post always makes the files of the whole job. A number above the machine's limit does not reach the post: the path is planned with the lower limit, and the lower limit makes the simulation old. Besides the checks above, a job is refused for a setup in which nothing is cut, for a blank whose thickness at a cut is not certain, for a thread that the machine cannot cut, for a template that cannot be used and for a machine that is no longer there. What was posted is remembered on this computer for a project that has a file, and otherwise while the project is open.
+
 **Verification.** GoogleTest has one refusing case for every reason, checks combinations, and calls the C interface directly. Each test also compares the output folder before and after. Qt Test checks the dialog. For each reason there is a job that is refused for it, and the folder is unchanged afterwards.
```
