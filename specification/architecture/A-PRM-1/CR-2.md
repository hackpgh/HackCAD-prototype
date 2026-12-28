---
id: A-PRM-1.CR-2
target: A-PRM-1
kind: correction
version: pending
date: 2026-12-28
issue: "#85"
summary: "as built (#85): tolerances are kept as deviations beside the settings of a feature; which sizes take none; the table of fits names its source; own values, unknown side and sizes that leave the table"
from: 7115e421d489
to: a9f44de038ae
---

## Clauses

@ P6 insert after P5
+ provides: the smallest and largest size that a tolerance allows, and the built-in table of ISO 286 fits with its source

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -5 +5,3 @@
 The engine is a pure function from a parameter table to values, with no knowledge of features. The document store asks it to check an expression before a command is accepted; the evaluator asks it for values.
+
+**Tolerances and fits.** `src/core/tolerance` works out what a tolerance allows and looks up fits in `data/fits/iso-286.json` (#85). The table is read-only data that names its source; codes and sizes outside it are refused, never estimated.
```
