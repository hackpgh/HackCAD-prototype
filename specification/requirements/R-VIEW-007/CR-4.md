---
id: R-VIEW-007.CR-4
target: R-VIEW-007
kind: editorial
version: 0.21.4
date: 2026-12-30
issue: 402
summary: "audit (#402): test case for the mode on every body, partly tested (#408)"
from: a566cac68bff
to: caf133bbf26f
---

## Clauses

(none)

## Files

```diff
--- /dev/null
+++ b/TC-3.md
@@ -0,0 +1,13 @@
+---
+id: TC-3
+title: Every body takes the mode
+verifies: [C6]
+---
+
+**Runner.** Qt Test (shell). Sections, joints and machined faces are covered by tests/shell/viewport_display_test.cpp, assembly_joints_test.cpp and viewport_machined_test.cpp; the rest has no test yet (#408).
+
+**Given** a project with placed parts, a folded sub-assembly, variants and a circuit board with parts, a sketch and a reference picture.
+
+**When** each mode is chosen, also in the exploded view.
+
+**Then** every body is drawn in that mode, and the grid, sketches, reference pictures, marks, labels, flat pages and history pictures look as before.
```
