---
id: R-CAM-004.CR-4
target: R-CAM-004
kind: correction
version: pending
date: 2026-12-31
issue: 97
summary: "as built (#97): a machine is Ready only when its units, its file mode and who starts its spindle are known as well"
from: 641d0825ee21
to: 462cf16549fe
---

## Clauses

@ C2 edit
~ A-PROF-1 MUST report a profile as Ready only when all travels, feeds and spindle speeds are finite and greater than zero, the lowest spindle speed is not above the highest, the {+units, the file mode and who starts the spindle are known, the +}template is valid, and no air-cut confirmation is outstanding.

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -3,3 +3,3 @@
 - The profile store must hold, for each machine, its travel in X, Y and Z, the maximum feed in X/Y and in Z, the lowest and highest spindle speed, who starts the spindle (the G-code or the member by hand), the output units, the file mode, the way Z is measured again after a bit change, bitsetter, probe and tapping support, axis directions and scales, a dialect template, and where each value came from (measured, published or not set).
-- The profile store must report a profile as Ready only when all travels, feeds and spindle speeds are finite and greater than zero, the lowest spindle speed is not above the highest, the template is valid, and no air-cut confirmation is outstanding.
+- The profile store must report a profile as Ready only when all travels, feeds and spindle speeds are finite and greater than zero, the lowest spindle speed is not above the highest, the units, the file mode and who starts the spindle are known, the template is valid, and no air-cut confirmation is outstanding.
 - The profile store must report a profile whose file mode is one file per setup as Not ready while its template's bit-change block is empty.
```
