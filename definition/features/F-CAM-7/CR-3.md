---
id: F-CAM-7.CR-3
target: F-CAM-7
kind: correction
version: 0.3.2
date: 2026-12-14
issue: 146
summary: "original wording restored: the audit's measure could not be met by an ordinary image, or was weaker than the intent (#146)"
from: e610b1a568df
to: 01380eb85657
---

## Clauses

@ AC1 edit
~ A 16-bit image gives a {+smooth +}relief [-with-]{+at+} the chosen width and [-maximum -]depth,[- with no step between neighbouring pixels larger than one grey level of the image,-] and swapping the high shade turns it inside out (UC-1).

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -14,3 +14,3 @@
 
-- A 16-bit image gives a relief with the chosen width and maximum depth, with no step between neighbouring pixels larger than one grey level of the image, and swapping the high shade turns it inside out (UC-1).
+- A 16-bit image gives a smooth relief at the chosen width and depth, and swapping the high shade turns it inside out (UC-1).
 - A Blender sculpt imported as a mesh can be carved without remodelling it (UC-2).
```
