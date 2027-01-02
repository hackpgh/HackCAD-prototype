---
id: R-SKT-041.CR-3
target: R-SKT-041
kind: correction
version: pending
date: 2027-01-02
issue: "#428"
summary: "as built (#428): a sketch on a face, its projected edges and its references follow when a step before the one the face is named after changes"
from: efad4f944872
to: 49968c0640e8
---

## Clauses

(none)

## Files

```diff
--- /dev/null
+++ b/TC-8.md
@@ -0,0 +1,13 @@
+---
+id: TC-8
+title: A plane moves below a reference
+verifies: [C4, C6]
+---
+
+Framework: GoogleTest, `attach_earlier.a_shown_sketch_follows_the_plane`.
+
+**Given** a block with a cut; a sketch on its top that shows a sketch on the plane of the project, and a sketch on the plane of the project that shows a sketch on the block's top.
+
+**When** only the cut gets another size, so that the middle of the top moves.
+
+**Then** both references have the coordinates that they get in a new sketch at the same place.
--- a/prose.md
+++ b/prose.md
@@ -8,3 +8,3 @@
 
-- The reference turns and mirrors about the centre of its own outline. A move is a shift from where the source lies, so a moved reference still follows its source.
+- The reference turns and mirrors about the centre of its own outline. A move is a shift from where the source lies, so a moved reference still follows its source. It is brought in line too when the face under either of the two sketches moves.
 - Where the two sketches are not parallel, a circle is seen as an ellipse, an arc as a spline through 17 points, and what is seen edge-on as a line.
@@ -25 +25,2 @@
 - TC-7 (Qt Test): The list of references.
+- TC-8 (GoogleTest): A plane moves below a reference.
```
