---
id: R-CAM-040.CR-2
target: R-CAM-040
kind: clarification
version: pending
date: 2026-12-30
issue: 423
summary: "as built (#423): a cut through the part is refused at a depth that it would not end at"
from: 7fc0a431c271
to: b7d18e1f55b3
---

## Clauses

(none)

## Files

```diff
--- a/TC-4.md
+++ b/TC-4.md
@@ -8,6 +8,6 @@
 
-**Given** a pocket, a bored hole and a countersink in blanks that are thicker than the part.
+**Given** a pocket, a bored hole, a countersink and a contour through the part in blanks that are thicker than the part.
 
-**When** a depth is typed that ends above the part, above the hole, below the hole's floor, or is not the depth of the screw head.
+**When** a depth is typed that ends above the part, above the hole, below the hole's floor, is not the depth of the screw head, or lies between the underside of the part and the end of the cut through it.
 
-**Then** each is refused with a reason that counts from the top of the blank, and the depth of the screw head typed as shown is accepted.
+**Then** each is refused with a reason that counts from the top of the blank, and the depth of the screw head typed as shown is accepted. The thickness of the part or of the blank, typed for the contour, is accepted as "through".
```
