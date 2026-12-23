---
id: R-PRM-015.CR-1
target: R-PRM-015
kind: correction
version: pending
date: 2026-12-23
issue: "#54"
summary: "as built (#54): a clicked row brings the model to its sizes at once, without animation"
from: 9a3f54ac22ec
to: d70fdd795152
---

## Clauses

@ C2 edit
~ A-REND-1 MUST [-animate-]{+bring+} the model to the new sizes [-within-]{+at+} [-400-]{+once,+} [-ms,-]{+without+} [-and-]{+animating+} [-cut to them when the OS asks for reduced motion.-]{+them.+}

## Files

```diff
--- a/TC-2.md
+++ b/TC-2.md
@@ -12,2 +12,2 @@
 
-**Then** the last camera and size change ends within 400 ms, and in one frame; each row has a 160 × 110 picture.
+**Then** the model is at the sizes of Drivers in one frame both times; each row has a 160 × 110 picture.
```
