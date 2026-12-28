---
id: M-FEAT-1.CR-4
target: M-FEAT-1
kind: correction
version: pending
date: 2026-12-28
issue: "#85"
summary: "as built (#85): tolerances are kept as deviations beside the settings of a feature; which sizes take none; the table of fits names its source; own values, unknown side and sizes that leave the table"
from: f67d905133fd
to: 9b5c644cbd4a
---

## Clauses

@ F11 insert after F10
+ tolerances: map · optional — by the name of a setting, or the ID of a rule of a sketch, how far that size may be off: the type (plusMinus, deviations, limits or fit), the upper and lower deviation as a value in mm or degrees with its formula, and the code of a fit; the geometry never reads it

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -1 +1 @@
-One step in the history: a sketch, an extrude, a fillet, a joint cut. It stores its type, what it refers to and its settings. The ordered list of features is the timeline the user sees (SRC-15#p46). Modules add their own types, so the settings are checked against the schema of the type.
+One step in the history: a sketch, an extrude, a fillet, a joint cut. It stores its type, what it refers to and its settings. A tolerance of a size stands beside the settings and not in them, because no step computes with it. The ordered list of features is the timeline the user sees (SRC-15#p46). Modules add their own types, so the settings are checked against the schema of the type.
```
