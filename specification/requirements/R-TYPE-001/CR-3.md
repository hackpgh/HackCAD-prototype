---
id: R-TYPE-001.CR-3
target: R-TYPE-001
kind: correction
version: 0.19.12
date: 2026-12-20
issue: "#41"
summary: "As built (#41): Draft is an own tool of 3D print, after Shell (print3d split, shell, draft, fits, colour, orient, text), so that moulds and printed parts that come out of a mould find it beside Shell"
from: a10b60179078
to: 341e6050d458
---

## Clauses

(none)

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -7,3 +7,3 @@
 | Exports | PDF, CSV, DXF | STL, 3MF | G-code, STL | PDF, DXF, STEP |
-| Tools first | cut from stock, joinery, arrange, exploded view | split with pins, shell, fits, colour, orient | board, place part, route, enclosure | hole wizard, thread, pocket, chamfer, tolerance |
+| Tools first | cut from stock, joinery, arrange, exploded view | split with pins, shell, draft, fits, colour, orient | board, place part, route, enclosure | hole wizard, thread, pocket, chamfer, tolerance |
 
```
