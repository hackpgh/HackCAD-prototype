---
id: SCR-MODEL-02.CR-5
target: SCR-MODEL-02
kind: correction
version: 0.13.0
date: 2026-12-18
issue: "#34"
summary: "as built (#34): a Used by chip finishes the sketch, opens the step's panel and opens the sketch again when it closes (R-HIST-014 C2, SCR-MODEL-04 E5); no Fix on a red chip yet; a step no tool's panel can show is selected and shown (SCR-MODEL-02 I3); the model changes at OK or Back to latest"
pins: [definition@0.7.1]
from: 1334a05863e6
to: c065b12dedfb
---

## Clauses

@ I3 replace
- double-click a step → its panel or sketch opens for editing (SCR-MODEL-04).
+ double-click a step → its panel or sketch opens for editing (SCR-MODEL-04); a step no tool's panel can show (an extrude of a box without a sketch, a pattern of steps, a mirror no longer linked, an idler end) is selected and shown.

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -3 +3,3 @@
 A single click rolls back and a double-click edits, as in Fusion. Hovering only looks.
+
+As built, a step opened again by a double-click or Edit fills its tool's panel; the model changes when OK or Back to latest is clicked, not while the values are typed. The fillet's edges show without the letter badges they have while being picked.
```
