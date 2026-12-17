---
id: A-SOLV-1.CR-6
target: A-SOLV-1
kind: correction
version: 0.10.15
date: 2026-12-16
issue: "#178"
summary: "as built (#178): audit of the specification against the code at cdc21fa8; clauses, tests and prose of the card, naming, rebuild, dimension, files and shell as built"
from: 9975ed0295bf
to: 655e9c7564b3
---

## Clauses

@ P7 insert after P6
+ provides: lock position — the rules that hold the shapes of a selection where they are, adding only what is missing, and the dimension that a pick gives, with the size that a reference dimension measures
@ K5 insert after K4
+ The conflict report of a new rule SHOULD be complete within 3 s, and within 0.2 s on average, for the sketches of 200 shapes of the test corpus; it MUST name the same rules and the same ways whatever was asked before

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -8,2 +8,2 @@
 
-**As built.** The solver is in `src/core/sketch`: `solver.cpp` (solve, free directions, drag), `gcs_model.h` and `gcs_model.cpp` (a sketch as PlaneGCS works on it: solving, dragging and the checks of a result), `gcs_rules.*` (what each constraint type becomes, in one place: a type has an enumerator, a name and a `case`, and a type left out does not compile) `freedom.cpp` and `missing.cpp` (what is free of each shape, and what is still missing); these are the only files that know PlaneGCS and Eigen. The same folder holds what a sketch needs besides solving: drawing of shapes, suggestions while drawing, the editing commands (fillet, offset, trim, mirror, spline points), regions and the saved form. Conflicts are listed by PlaneGCS as the rules that disagree or repeat; explaining them with fixes, and the placement of parts, wait for their stages.
+**As built.** The solver is in `src/core/sketch`: `solver.cpp` (solve, free directions, drag), `gcs_model.h` and `gcs_model.cpp` (a sketch as PlaneGCS works on it: solving, dragging and the checks of a result), `gcs_rules.*` (what each constraint type becomes, in one place: a type has an enumerator, a name and a `case`, and a type left out does not compile) `freedom.cpp` and `missing.cpp` (what is free of each shape, and what is still missing); these are the only files that know PlaneGCS and Eigen. The same folder holds what a sketch needs besides solving: drawing of shapes, suggestions while drawing, the editing commands (fillet, offset, trim, mirror, spline points), regions and the saved form. `clash.cpp` explains a new or changed rule that cannot hold: it halves the rules until the fewest that still clash are left (QuickXplain), names them in one sentence, and solves each way out before it is offered; a large sketch is judged first by what lies near the rule and by the rules that its sparse equations blame, with `solve_patiently()` for far starts. `lock_position.cpp`, `fits.cpp`, `dimensions.cpp`, `measure.cpp`, `sizes.cpp` and `standing.cpp` give Lock position, the rules that fit a selection, the dimension that a pick gives and what it measures, formulas for sizes, and what a sketch still needs. The search remembers nothing from an earlier one, so a card is the same in any order. Over 440 wishes on 11 sketches the clashes take 0.17 s on average and one, the frame of 544 rules, takes 4.7 s, so K5 is met on average only. The placement of parts waits for its stage.
```
