---
id: R-DRW-001.CR-1
target: R-DRW-001
kind: correction
version: 0.20.14
date: 2026-12-22
issue: "#67"
summary: "as built (#67): R-DRW-001 TC-2 is made on Tabloid with a recess below, since on Letter the plate's views fit only at 1:8; SCR-DRAW-01 E2 lists sheets with their paper size and Delete sheet in a column beside the sheet, E7 also turns tangent edges and reference bodies on and off with the scales of the document's units, I3's hint; DLG-DRAW-01 S2 names the smallest scale of the units and offers Use <larger sheet>"
from: 268738bc80cb
to: 8d9817dd6801
---

## Clauses

(none)

## Files

```diff
--- a/TC-2.md
+++ b/TC-2.md
@@ -8,3 +8,3 @@
 
-**Given** a 20 × 14 × 3/4 in plate with two slots on top and a recess below, the Woodworking plan template, Letter landscape,
+**Given** a 20 × 14 × 3/4 in plate with a recess below, the Woodworking plan template, Tabloid landscape (on Letter its views fit only at 1:8),
 **when** a sheet is made,
```
