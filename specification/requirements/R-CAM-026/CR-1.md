---
id: R-CAM-026.CR-1
target: R-CAM-026
kind: revision
version: 0.3.0
date: 2026-12-14
summary: The Genmitsu is out of scope until its controller exists (SRC-32)
from: b77442a35e62
to: d39edfc2fe85
---

## Clauses

(none)

## Files

```diff
--- a/TC-M1.md
+++ b/TC-M1.md
@@ -2,3 +2,3 @@
 id: TC-M1
-title: A change on the Genmitsu
+title: A change on the Shapeoko
 verifies: [C2, C5, C6, C7]
@@ -8,3 +8,3 @@
 
-**Given** the block supplied by the space, a profile with measured travel, two bits of clearly different length, foam as the work, and a second person at the emergency stop.
+**Given** the Shapeoko 3 XL with its profile checked against the machine (R-CAM-004.TC-M1), two bits of clearly different length, foam as the work, and a second person at the emergency stop.
 
@@ -12,2 +12,2 @@
 
-**Then** the spindle stops and is clear before the change, the bitsetter measures the new bit, the spindle runs again before the bit goes down, and both cuts are 1 mm deep within 0.1 mm.
+**Then** the spindle stops and is clear before the change, the job waits while the member fits the new bit and touches off Z, the spindle runs again before the bit goes down, and both cuts are 1 mm deep within 0.1 mm.
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,2 @@
-**Requirement.** A machine profile says whether a job is written as one file per setup, with the bit changes inside it, or as one file per bit for machines that cannot change during a job. What happens at a change comes from the machine's template. HackCAD itself makes sure that the bit is clear of the work, that the spindle is stopped, and that the length of the old bit is never used for the new one. **Open point:** the Genmitsu runs controller software written by the space, with a bitsetter that measures Z again after each change (SRC-31). Two facts are still unknown: the command that this controller expects for a bit change, and whether the G-code or the controller starts the bitsetter. They are not guessed. Until the space supplies that block, the Genmitsu's template has an empty bit-change block, its profile cannot be Ready, and nothing can be posted to it, not even a job with a single bit.
+**Requirement.** A machine profile says whether a job is written as one file per setup, with the bit changes inside it, or as one file per bit for machines that cannot change during a job. What happens at a change comes from the machine's template. HackCAD itself makes sure that the bit is clear of the work, that the spindle is stopped, and that the length of the old bit is never used for the new one. The commands are never guessed: a template with an empty bit-change block is invalid, its profile cannot be Ready, and nothing can be posted to it, not even a job with a single bit.
 
@@ -14,2 +14,2 @@
 
-**Verification.** GoogleTest uses a made-up test template for machines with a bitsetter, because the real block is not known. It covers the order of the steps, empty and incomplete blocks and both file modes. The change on the Genmitsu is a manual test that can only run once its block is supplied. In every file with more than one bit, an independent reader finds each change made at the safe height, with the spindle stopped, and the spindle running again before the bit goes down.
+**Verification.** GoogleTest uses a made-up test template for machines with a bitsetter, because no shipped machine has one. It covers the order of the steps, empty and incomplete blocks and both file modes. One change is also tried by hand on the Shapeoko. In every file with more than one bit, an independent reader finds each change made at the safe height, with the spindle stopped, and the spindle running again before the bit goes down.
```
