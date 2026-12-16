---
id: A-SOLV-1.CR-4
target: A-SOLV-1
kind: correction
version: 0.10.6
date: 2026-12-16
issue: "#18"
summary: "as built (#18): the arrows (one for each direction, at most 12, none for a size), the words in the hint bar, Lock position on a shape or an empty place, the rebuild time after the message of the status bar, and what the solver says of whole shapes"
from: 487ce6b122d8
to: 7c4ffe6df7f3
---

## Clauses

@ P2 edit
~ provides: degrees of freedom — the count,[- and-] each free direction with the geometry it [-moves-]{+moves, how each shape can move as a whole, and the sizes and places that are still missing+}

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -8,2 +8,2 @@
 
-**As built.** The solver is in `src/core/sketch`: `solver.cpp` (solve, free directions, drag), `gcs_model.h` and `gcs_model.cpp` (a sketch as PlaneGCS works on it: solving, dragging and the checks of a result), `gcs_rules.*` (what each constraint type becomes, in one place: a type has an enumerator, a name and a `case`, and a type left out does not compile) and `freedom.cpp`; these four are the only files that know PlaneGCS and Eigen. The same folder holds what a sketch needs besides solving: drawing of shapes, suggestions while drawing, the editing commands (fillet, offset, trim, mirror, spline points), regions and the saved form. Conflicts are listed by PlaneGCS as the rules that disagree or repeat; explaining them with fixes, and the placement of parts, wait for their stages.
+**As built.** The solver is in `src/core/sketch`: `solver.cpp` (solve, free directions, drag), `gcs_model.h` and `gcs_model.cpp` (a sketch as PlaneGCS works on it: solving, dragging and the checks of a result), `gcs_rules.*` (what each constraint type becomes, in one place: a type has an enumerator, a name and a `case`, and a type left out does not compile) `freedom.cpp` and `missing.cpp` (what is free of each shape, and what is still missing); these are the only files that know PlaneGCS and Eigen. The same folder holds what a sketch needs besides solving: drawing of shapes, suggestions while drawing, the editing commands (fillet, offset, trim, mirror, spline points), regions and the saved form. Conflicts are listed by PlaneGCS as the rules that disagree or repeat; explaining them with fixes, and the placement of parts, wait for their stages.
```
