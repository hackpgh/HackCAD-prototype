---
id: A-SOLV-1.CR-1
target: A-SOLV-1
kind: correction
version: 0.8.0
date: 2026-12-15
issue: "#13"
summary: "as built (#13): the benchmark comparison is a Python build test, build.benchmarks; the timing test is skipped in sanitizer and unoptimised builds"
from: 8da6cec743db
to: c47ea691a3ce
---

## Clauses

(none)

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -4,2 +4,4 @@
 
-The component is stateless: a sketch and a drag target go in, positions and a report come out. Property tests throw random drags at it and check that constraints still hold and that the count of freedoms is right (SRC-15#p58). The repeatability limit of 1e-6 mm is assumed. PlaneGCS is LGPL, so it is built as its own shared library. Its upstream source also uses Boost.Graph headers; that extra dependency is to be evaluated when the solver is first added.
+The component is stateless: a sketch and a drag target go in, positions and a report come out. Property tests throw random drags at it and check that constraints still hold and that the count of freedoms is right (SRC-15#p58). The repeatability limit of 1e-6 mm is assumed. PlaneGCS is LGPL, so it is built as its own shared library from a pinned FreeCAD release. Its upstream source also uses Boost.Graph headers and FreeCAD's console and configuration headers; HackCAD supplies small stand-ins for these, so the only extra dependency is Eigen.
+
+Solving a whole sketch and finding what is free or in conflict are PlaneGCS's own. A drag step is not: PlaneGCS with a temporary drag rule solves densely and is too slow for a frame. A drag first meets the rules with the point pinned where the pointer is, using a sparse least-change Newton step over PlaneGCS's own rule errors and gradients; where the pointer is out of reach, it moves the point as near to the pointer as the rules allow, by steps along the rules followed by the same Newton step back onto them; only where both fail does it fall back to PlaneGCS with a temporary drag rule.
```
