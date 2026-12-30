---
id: R-WOOD-006.CR-2
target: R-WOOD-006
kind: editorial
version: 0.21.4
date: 2026-12-30
issue: 402
summary: "audit (#402): test case for the face of pocket holes, not yet tested (#408)"
from: 0dca1eb2d6c9
to: c631d32590ba
---

## Clauses

(none)

## Files

```diff
--- /dev/null
+++ b/TC-5.md
@@ -0,0 +1,13 @@
+---
+id: TC-5
+title: The face of the pocket holes
+verifies: [C9]
+---
+
+**Runner.** GoogleTest (core). No test yet (#408).
+
+**Given** a level shelf meeting a side, and an upright rail meeting a post.
+
+**When** a pocket-hole joint is made on each, and then the other face is asked for.
+
+**Then** the holes are in the lower broad face of the shelf and in the face of the rail towards the middle of the post, and afterwards in the opposite faces.
```
