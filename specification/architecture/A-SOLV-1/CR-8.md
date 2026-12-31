---
id: A-SOLV-1.CR-8
target: A-SOLV-1
kind: correction
version: pending
date: 2026-12-31
issue: "#105"
summary: "As built (#105): the placement of parts is solved by the assembly solver, so P5 is taken out"
from: 2336ac986dd1
to: 44639fb6b6bf
---

## Clauses

@ meta.realizes
- [F-SKT-1, F-SKT-2, F-SKT-3, F-SKT-4, F-SKT-5, F-SKT-6, F-SKT-7, F-SKT-8, F-ASM-4]
+ [F-SKT-1, F-SKT-2, F-SKT-3, F-SKT-4, F-SKT-5, F-SKT-6, F-SKT-7, F-SKT-8]
@ P5 delete
- provides: rigid 2D placement — parts as bodies with constraints, and their free directions (not built yet)

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -2,3 +2,3 @@
 
-The same solver places parts on boards and plates. There each part is a rigid body with two positions and an angle, and only the directions the solver reports as free may be moved by auto layout (SRC-15#p46).
+The parts of an assembly are not placed by it: the positioning constraints need the joints and links of the assembly at the same time, so A-ASM-1 solves them (#105).
 
@@ -8,2 +8,2 @@
 
-**As built.** The solver is in `src/core/sketch`: `solver.cpp` (solve, free directions, drag), `gcs_model.h` and `gcs_model.cpp` (a sketch as PlaneGCS works on it: solving, dragging and the checks of a result), `gcs_rules.*` (what each constraint type becomes, in one place: a type has an enumerator, a name and a `case`, and a type left out does not compile) `freedom.cpp` and `missing.cpp` (what is free of each shape, and what is still missing); these are the only files that know PlaneGCS and Eigen. The same folder holds what a sketch needs besides solving: drawing of shapes, suggestions while drawing, the editing commands (fillet, offset, trim, mirror, spline points), regions and the saved form. `clash.cpp` explains a new or changed rule that cannot hold: it halves the rules until the fewest that still clash are left (QuickXplain), names them in one sentence, and solves each way out before it is offered; a large sketch is judged first by what lies near the rule and by the rules that its sparse equations blame, with `solve_patiently()` for far starts. `lock_position.cpp`, `fits.cpp`, `dimensions.cpp`, `measure.cpp`, `sizes.cpp` and `standing.cpp` give Lock position, the rules that fit a selection, the dimension that a pick gives and what it measures, formulas for sizes, and what a sketch still needs. The search remembers nothing from an earlier one, so a card is the same in any order. Over 440 wishes on 11 sketches the clashes take 0.17 s on average and one, the frame of 544 rules, takes 4.7 s, so K5 is met on average only. The placement of parts waits for its stage.
+**As built.** The solver is in `src/core/sketch`: `solver.cpp` (solve, free directions, drag), `gcs_model.h` and `gcs_model.cpp` (a sketch as PlaneGCS works on it: solving, dragging and the checks of a result), `gcs_rules.*` (what each constraint type becomes, in one place: a type has an enumerator, a name and a `case`, and a type left out does not compile) `freedom.cpp` and `missing.cpp` (what is free of each shape, and what is still missing); these are the only files that know PlaneGCS and Eigen. The same folder holds what a sketch needs besides solving: drawing of shapes, suggestions while drawing, the editing commands (fillet, offset, trim, mirror, spline points), regions and the saved form. `clash.cpp` explains a new or changed rule that cannot hold: it halves the rules until the fewest that still clash are left (QuickXplain), names them in one sentence, and solves each way out before it is offered; a large sketch is judged first by what lies near the rule and by the rules that its sparse equations blame, with `solve_patiently()` for far starts. `lock_position.cpp`, `fits.cpp`, `dimensions.cpp`, `measure.cpp`, `sizes.cpp` and `standing.cpp` give Lock position, the rules that fit a selection, the dimension that a pick gives and what it measures, formulas for sizes, and what a sketch still needs. The search remembers nothing from an earlier one, so a card is the same in any order. Over 440 wishes on 11 sketches the clashes take 0.17 s on average and one, the frame of 544 rules, takes 4.7 s, so K5 is met on average only.
```
