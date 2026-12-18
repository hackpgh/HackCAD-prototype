---
id: R-FEAT-020.CR-1
target: R-FEAT-020
kind: correction
version: 0.14.5
date: 2026-12-18
issue: "#43"
summary: "as built (#43): the middle plane is a body's; Mirror's words are its description and card; the notices are quoted; TC-2 of R-FEAT-035 uses blocks; the tests are named"
from: b17a6517a612
to: 7fe499915a55
---

## Clauses

(none)

## Files

```diff
--- a/TC-1.md
+++ b/TC-1.md
@@ -13 +13,3 @@
 **Then** the copy has one slot 5.5 mm wide, with centres 10 mm apart along X, and no motor holes; the original still has five holes; both are 1 mm thicker.
+
+Test: `mirror_test` `from_a_mirrored_motor_mount`; without a footprint, `refused_without_a_motor_footprint` (code lost_reference).
--- a/TC-2.md
+++ b/TC-2.md
@@ -13 +13,3 @@
 **Then** it is enabled on the first, and grey with "Works on a copy of a motor mount" on the second.
+
+Test: `viewport_pattern_test` `onlyAMirroredMotorMountBecomesAnIdlerEnd`. The action is "Make this an idler end…" in the Insert menu of the Model workspace.
```
