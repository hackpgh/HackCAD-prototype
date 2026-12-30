---
id: F-MACH-2.CR-1
target: F-MACH-2
kind: clarification
version: 0.12.4
date: 2026-12-30
issue: "#402"
summary: "#402 audit: which dimensions take a tolerance and which fits are held, as built"
from: fc0013f0c1e2
to: e01a7266a520
---

## Clauses

@ C1 edit
~ Must: any {+length or angle +}dimension{+ that drives the model, or that exists only on a sheet,+} can carry a tolerance, as plus and minus or as two limits (MC-2).
@ AC5 insert after AC4
+ Fits are worked out for the holes H7, H8, H9 and H11 and the shafts c11, d9, f7, g6, h6, k6, n6, p6 and s6 up to 120 mm; another size or code is refused with what is held named (UC-1).

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -2,2 +2,2 @@
 
-**Change.** Any dimension can have a tolerance: plus and minus, or an upper and a lower limit. For a hole or a shaft, the member picks what the parts should do (slide, locate, press) and HackCAD gives the ISO 286 code and the limits for that size. The model keeps its plain size; the tolerance travels with the dimension to the drawing and to the CNC job.
+**Change.** Any length or angle dimension can have a tolerance: plus and minus, or an upper and a lower limit. For a hole or a shaft, the member picks what the parts should do (slide, locate, press) and HackCAD gives the ISO 286 code and the limits for that size. The model keeps its plain size; the tolerance travels with the dimension to the drawing and to the CNC job.
```
