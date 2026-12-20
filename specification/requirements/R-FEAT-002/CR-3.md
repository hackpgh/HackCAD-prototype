---
id: R-FEAT-002.CR-3
target: R-FEAT-002
kind: editorial
version: 0.19.8
date: 2026-12-19
issue: "#278"
summary: "audit (#278): test cases backfilled for R-FEAT-002 C9, R-HIST-005 C14 C15, R-HIST-006 C11 (tests of #263); A-EVAL-1 as built (Step::after, left_by, preview thread start), A-API-1 hc_wait_rebuild in tests, R-VIEW-002 release attribution"
from: 41b075ecb522
to: cee3b3014a36
---

## Clauses

(none)

## Files

```diff
--- /dev/null
+++ b/TC-7.md
@@ -0,0 +1,13 @@
+---
+id: TC-7
+title: A negative distance goes the other way
+verifies: [C9]
+---
+
+Framework: Qt Test (viewport_extrude_test aNegativeDistanceGoesTheOtherWay).
+
+**Given** a part with a sketch of two rectangles, the view from above, and Extrude open with one region picked.
+
+**When** "-6" is typed into the distance field and Enter is pressed.
+
+**Then** Extrude ends with a step extrude-1 whose body reaches from z = -6 to z = 0 within 1e-6 mm, and the step's settings hold the distance 6 with the way reversed, not a negative length.
```
