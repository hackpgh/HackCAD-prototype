---
id: R-VIEW-003.CR-4
target: R-VIEW-003
kind: revision
version: pending
date: 2026-12-30
issue: "#424"
summary: "as built (#424): a sketch on a face catches the corners of the body, and seven rough edges of the tutorials"
from: bac470f672f0
to: dedc1464472a
---

## Clauses

@ C1 edit
~ A-REND-1 MUST find the face, edge or vertex under the pointer, preferring a vertex and then an edge within 6 px over a [-face.-]{+face, but on a narrow face within no more than a third of its width from each side.+}

## Files

```diff
--- /dev/null
+++ b/TC-6.md
@@ -0,0 +1,13 @@
+---
+id: TC-6
+title: The middle of a narrow face
+verifies: [C1]
+---
+
+Framework: GoogleTest, `scene.the_middle_of_a_narrow_face_is_the_face`.
+
+**Given** a plate seen from the side, so that its edge face is 4, 6, 9, 11 and 15 px high.
+
+**When** the pointer is in the middle of that face, on its edge, and beside it.
+
+**Then** the middle gives the face, the edge and the place beside it give the edge.
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,2 @@
-**Requirement.** The face, edge or corner point under the pointer lights up in light blue. Close to an edge or point (within 6 px, assumed) that one wins over the face. A click selects exactly what was lit and shows it in blue with a thicker outline. Shift adds or removes; empty space or Esc clears. A double-click takes a chain of tangent edges or the whole body. Dragging a box from left to right takes the bodies that lie inside it; from right to left it also takes those it touches. A box never takes single faces or edges. There is one selection for the whole project, shared by the tree, the view, the timeline and all workspaces. What no longer exists is not selected any more.
+**Requirement.** The face, edge or corner point under the pointer lights up in light blue. Close to an edge or point (within 6 px, assumed) that one wins over the face. On a face so narrow that its two edges would leave no room, each gets a third of the width at most, so the middle third is always the face; beside the face the 6 px stay. A click selects exactly what was lit and shows it in blue with a thicker outline. Shift adds or removes; empty space or Esc clears. A double-click takes a chain of tangent edges or the whole body. Dragging a box from left to right takes the bodies that lie inside it; from right to left it also takes those it touches. A box never takes single faces or edges. There is one selection for the whole project, shared by the tree, the view, the timeline and all workspaces. What no longer exists is not selected any more.
 
```
