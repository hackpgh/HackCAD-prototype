---
id: F-MACH-1.CR-1
target: F-MACH-1
kind: clarification
version: 0.12.4
date: 2026-12-30
issue: "#402"
summary: "#402 audit: how many metal sizes and which alloys, as built"
from: 4788e9105d4d
to: 24a4c2f0abed
---

## Clauses

@ AC4 insert after AC3
+ Each shape has at least five inch and five metric sizes, and each size is offered in the alloys that its source sells (UC-1).

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -2,2 +2,2 @@
 
-**Change.** Metal stock is a shelf in the library, like lumber: flat bar, plate, round, square, tube and angle, in inch and metric sizes and in the common alloys. The member drags one in, sets its length, and works from there. The part knows what it is made of, which the drawing and the CNC job use later.
+**Change.** Metal stock is a shelf in the library, like lumber: flat bar, plate, round, square, tube and angle, in inch and metric sizes and in the alloys that the sources sell them in. The member drags one in, sets its length, and works from there. The part knows what it is made of, which the drawing and the CNC job use later.
```
