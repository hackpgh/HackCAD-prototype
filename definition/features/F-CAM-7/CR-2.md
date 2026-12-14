---
id: F-CAM-7.CR-2
target: F-CAM-7
kind: editorial
version: 0.3.1
date: 2026-12-14
issue: "#146"
summary: "Prose of F-VIEW-6 and F-CAM-7 follows the measurable AC1 (audit, #146)"
from: adb6484a0906
to: e610b1a568df
---

## Clauses

(none)

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -14,3 +14,3 @@
 
-- A 16-bit image gives a smooth relief at the chosen width and depth, and swapping the high shade turns it inside out (UC-1).
+- A 16-bit image gives a relief with the chosen width and maximum depth, with no step between neighbouring pixels larger than one grey level of the image, and swapping the high shade turns it inside out (UC-1).
 - A Blender sculpt imported as a mesh can be carved without remodelling it (UC-2).
```
