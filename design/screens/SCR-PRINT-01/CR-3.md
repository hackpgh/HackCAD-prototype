---
id: SCR-PRINT-01.CR-3
target: SCR-PRINT-01
kind: revision
version: pending
date: 2026-12-30
issue: "#418"
summary: "as built (#418): one count for every list: the cut list, lumber order, sheet layout, plan set, print quantities and export by process count each part as often as it is placed in Assembly, and name the drawn parts that are not placed"
pins: [definition@0.12.4]
from: 259437cee06e
to: 3578e7a33714
---

## Clauses

@ E3 replace
- Bodies list | bodies with the print process | name, swatch, quantity, and "fits" or "too big"
+ Bodies list | bodies with the print process | name, swatch, quantity, and "fits" or "too big"; the quantity is as often as the part is placed until the member chooses one, and the line below it says "As placed in Assembly: ‹n›", "Assembly needs ‹n›" or "Not counted in Assembly"

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,2 @@
-The place where bodies become plates. It appears in 3D print projects, or once any body is marked for printing. The slicer is the next stop, so this tab only decides what the slicer cannot know: colour, orientation, quantity and grouping.
+The place where bodies become plates. It appears in 3D print projects, or once any body is marked for printing. The slicer is the next stop, so this tab only decides what the slicer cannot know: colour, orientation, quantity and grouping. The quantity starts from Assembly, so that a newcomer who placed four feet gets four; a number that the member chose stays.
 
```
