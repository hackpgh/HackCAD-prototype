---
id: R-ELEC-036.CR-2
target: R-ELEC-036
kind: editorial
version: pending
date: 2026-12-31
issue: 123
summary: "as built (#123): the library has the sizes of six packs"
from: 83228b386544
to: 098a1f4c6865
---

## Clauses

(none)

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,2 @@
-**Requirement.** The library has a flat battery with the sizes of three packs that are sold, and any other size can be typed. Placed on a part, it brings its pocket along: ribs 4 mm high and two slots for a strap, with 1 mm of room on every side. Design check shows the distance to the board.
+**Requirement.** The library has a flat battery with the sizes of six packs that are sold, and any other size can be typed. Placed on a part, it brings its pocket along: ribs 4 mm high and two slots for a strap, with 1 mm of room on every side. Design check shows the distance to the board.
 
@@ -4,3 +4,3 @@
 
-**Rationale.** LiPo cells swell with age, and a punctured or shorted cell can catch fire. The model cannot know whether a cell is protected, so it asks (UF-61). The clearance and rib height are the tutorial's; the 5 mm and the warning below 1 mm are assumed. No source was found for how much room a cell needs to swell, so the panel names that as not checked. The sizes of the three packs are those of their sellers (checked 2026-12-31); the size of a 4000 mAh pack could not be confirmed, so it is measured and typed.
+**Rationale.** LiPo cells swell with age, and a punctured or shorted cell can catch fire. The model cannot know whether a cell is protected, so it asks (UF-61). The clearance and rib height are the tutorial's; the 5 mm and the warning below 1 mm are assumed. No source was found for how much room a cell needs to swell, so the panel names that as not checked. The sizes of the six packs are those of their sellers (checked 2026-12-31); the size of a 4000 mAh pack could not be confirmed, so it is measured and typed.
 
```
