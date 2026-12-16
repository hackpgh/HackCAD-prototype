---
id: A-SOLV-1.CR-3
target: A-SOLV-1
kind: correction
version: 0.10.3
date: 2026-12-15
issue: "#170"
summary: "as built (#170): the solver's files are solver.cpp, gcs_model.h/.cpp, gcs_rules.*; one place for the rules of a constraint type"
from: 61c766140a6f
to: 487ce6b122d8
---

## Clauses

(none)

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -8,2 +8,2 @@
 
-**As built.** The solver is in `src/core/sketch`: `solver.cpp` (solve, free directions, drag), `gcs_model.h` and `gcs_rules.*` (the only places that know PlaneGCS), and `freedom.cpp`. The same folder holds what a sketch needs besides solving: drawing of shapes, suggestions while drawing, the editing commands (fillet, offset, trim, mirror, spline points), regions and the saved form. Conflicts are listed by PlaneGCS as the rules that disagree or repeat; explaining them with fixes, and the placement of parts, wait for their stages.
+**As built.** The solver is in `src/core/sketch`: `solver.cpp` (solve, free directions, drag), `gcs_model.h` and `gcs_model.cpp` (a sketch as PlaneGCS works on it: solving, dragging and the checks of a result), `gcs_rules.*` (what each constraint type becomes, in one place: a type has an enumerator, a name and a `case`, and a type left out does not compile) and `freedom.cpp`; these four are the only files that know PlaneGCS and Eigen. The same folder holds what a sketch needs besides solving: drawing of shapes, suggestions while drawing, the editing commands (fillet, offset, trim, mirror, spline points), regions and the saved form. Conflicts are listed by PlaneGCS as the rules that disagree or repeat; explaining them with fixes, and the placement of parts, wait for their stages.
```
