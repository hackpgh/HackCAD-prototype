---
id: R-SKT-026.CR-2
target: R-SKT-026
kind: revision
version: pending
date: 2026-12-30
issue: "#424"
summary: "as built (#424): a sketch on a face catches the corners of the body, and seven rough edges of the tutorials"
from: b22564d5af47
to: 892cd199df80
---

## Clauses

@ C10 insert after C9
+ A-EVAL-1 MUST look for a source edge in the body as it stood before the sketch, and in the present body only for an edge that a later step made.

## Files

```diff
--- /dev/null
+++ b/TC-8.md
@@ -0,0 +1,13 @@
+---
+id: TC-8
+title: The sketch cuts its own edge away
+verifies: [C10, C4]
+---
+
+Framework: GoogleTest, `sketch_on_body.follows_the_body` and `sketch_on_body.follows_an_earlier_cut`.
+
+**Given** a sketch on a box, tied to two edges at a corner.
+
+**When** a cut made from the sketch takes that corner away, and the box is then made larger.
+
+**Then** the projected edges are still linked and lie on the edges of the larger box.
--- a/prose.md
+++ b/prose.md
@@ -3,2 +3,4 @@
 Each copied edge stays linked to its source. When the source part changes, the copy changes before the sketch is solved, and everything measured from it follows. Projected lines cannot be dragged and never count as free. They can close a region, so a projected hole becomes a hole. Of a face, edges that lie above each other come once. Projecting the same edge twice does nothing, and an edge that was built from this very sketch is refused with that reason.
+
+A cut made from the sketch often takes away the very edge the sketch holds on to. The link is not lost by that: the edge is looked for in the body as it was before the sketch (C10).
 
@@ -15 +17,2 @@
 - TC-7 (GoogleTest): An upright side, a pipe and a post.
+- TC-8 (GoogleTest): The sketch cuts its own edge away.
```
