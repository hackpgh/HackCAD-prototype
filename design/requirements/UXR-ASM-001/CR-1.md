---
id: UXR-ASM-001.CR-1
target: UXR-ASM-001
kind: correction
version: pending
date: 2026-12-31
issue: "#105"
summary: "As built (#105): the dashes of a free part are its own edges in ink; when the marks are shown, and that only the tag marks a free part without shading"
pins: [definition@0.12.4]
from: 4af2b1ecb0ef
to: e88997dadc09
---

## Clauses

@ C1 edit
~ Placed parts MUST be drawn solid; partly placed parts MUST show an arrow for each direction still free; free parts MUST have a dashed outline and a "free" [-tag.-]{+tag, in the shaded displays; without shading the tag alone marks them.+}
@ C3 insert after C2
+ The marks MUST be shown while the Position panel is open or the open assembly has a positioning constraint, and MUST be left out while parts are drawn apart by Explode.

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -1 +1,3 @@
-The colours follow the UX design: solid ink, blue arrows, and blue dashes.
+A free part is drawn faint, with its own edges dashed in the ink that solid parts have; the arrows are blue. The edges and the shape of the marks carry the difference, so it does not rest on colour.
+
+An assembly without any positioning constraint shows no marks, since every part of it that no joint holds would be dashed. The count in the status block is always there.
```
