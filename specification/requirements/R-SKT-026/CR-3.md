---
id: R-SKT-026.CR-3
target: R-SKT-026
kind: correction
version: pending
date: 2027-01-02
issue: "#428"
summary: "as built (#428): a sketch on a face, its projected edges and its references follow when a step before the one the face is named after changes"
from: 892cd199df80
to: b3a1c5f38f0a
---

## Clauses

(none)

## Files

```diff
--- /dev/null
+++ b/TC-9.md
@@ -0,0 +1,13 @@
+---
+id: TC-9
+title: The plane moves, the source does not
+verifies: [C1, C4]
+---
+
+Framework: GoogleTest, `attach_earlier.projected_edges_follow_the_plane`.
+
+**Given** a sketch on the side of a block, with an edge of a post in another part projected into it.
+
+**When** the sketch that the block was extruded from gets another size, so that the side and its middle move; that is undone and redone; and the size is changed again while the timeline is rolled back to before the block.
+
+**Then** the projected edge has each time the coordinates that the same edge gets in a new sketch on that side.
--- a/prose.md
+++ b/prose.md
@@ -2,3 +2,3 @@
 
-Each copied edge stays linked to its source. When the source part changes, the copy changes before the sketch is solved, and everything measured from it follows. Projected lines cannot be dragged and never count as free. They can close a region, so a projected hole becomes a hole. Of a face, edges that lie above each other come once. Projecting the same edge twice does nothing, and an edge that was built from this very sketch is refused with that reason.
+Each copied edge stays linked to its source. When the source part changes, the copy changes before the sketch is solved, and everything measured from it follows. The copy also changes when the source stays and the face that the sketch lies on moves. Projected lines cannot be dragged and never count as free. They can close a region, so a projected hole becomes a hole. Of a face, edges that lie above each other come once. Projecting the same edge twice does nothing, and an edge that was built from this very sketch is refused with that reason.
 
@@ -18 +18,2 @@
 - TC-8 (GoogleTest): The sketch cuts its own edge away.
+- TC-9 (GoogleTest): The plane moves, the source does not.
```
