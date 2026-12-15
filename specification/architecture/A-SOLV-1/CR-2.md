---
id: A-SOLV-1.CR-2
target: A-SOLV-1
kind: correction
version: 0.10.1
date: 2026-12-15
issue: "#168"
summary: "audit (#168): items brought in line with what is built; R-VIEW-015 gains C11 (size of the row, F-VIEW-1.AC13) and TC-3, R-SKT-012 TC-8 for C8"
from: c47ea691a3ce
to: 61c766140a6f
---

## Clauses

@ P1 edit
~ provides: [-`solve(sketch,-]{+`solve(sketch)`+} [-drag)`-]{+and a `Drag` that is stepped to the pointer+} — new positions, or the reason there is no solution
@ P3 edit
~ provides: conflict report — the constraints that [-disagree,-]{+disagree and+} the redundant [-ones,-]{+ones+} [-and the-]{+(the+} fixes that would resolve it{+ are not built yet)+}
@ P4 edit
~ provides: [-valid-]{+refusal+} [-constraints for-]{+of+} a [-selection,-]{+constraint that does not fit its entities,+} and auto-constraint suggestions while drawing
@ P5 edit
~ provides: rigid 2D placement — parts as bodies with constraints, and their free directions{+ (not built yet)+}
@ P6 insert after P5
+ provides: the sketch editing that needs the solver — fillet, offset, trim and extend, mirror and splines
@ K1 edit
~ A [-solve-]{+drag step+} of a sketch with 200 entities SHOULD finish in under 16 ms{+ at the 95th percentile+}

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -7 +7,3 @@
 Solving a whole sketch and finding what is free or in conflict are PlaneGCS's own. A drag step is not: PlaneGCS with a temporary drag rule solves densely and is too slow for a frame. A drag first meets the rules with the point pinned where the pointer is, using a sparse least-change Newton step over PlaneGCS's own rule errors and gradients; where the pointer is out of reach, it moves the point as near to the pointer as the rules allow, by steps along the rules followed by the same Newton step back onto them; only where both fail does it fall back to PlaneGCS with a temporary drag rule.
+
+**As built.** The solver is in `src/core/sketch`: `solver.cpp` (solve, free directions, drag), `gcs_model.h` and `gcs_rules.*` (the only places that know PlaneGCS), and `freedom.cpp`. The same folder holds what a sketch needs besides solving: drawing of shapes, suggestions while drawing, the editing commands (fillet, offset, trim, mirror, spline points), regions and the saved form. Conflicts are listed by PlaneGCS as the rules that disagree or repeat; explaining them with fixes, and the placement of parts, wait for their stages.
```
