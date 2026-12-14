---
id: R-VIEW-003.CR-1
target: R-VIEW-003
kind: revision
version: 0.4.3
date: 2026-12-14
issue: 6
summary: "as built (#6): a dragged box takes whole bodies (C6), and what is gone leaves the selection (C8)"
from: 4ae3626a3b6d
to: 06113c884a50
---

## Clauses

@ C6 edit
~ A-UI-1 MUST select with a drag from left to right the [-items-]{+bodies+} entirely inside the box, and from right to left also those it crosses.
@ C8 insert after C7
+ A-UI-1 MUST take an item out of the selection when its body is removed or another project is opened.

## Files

```diff
--- /dev/null
+++ b/TC-4.md
@@ -0,0 +1,11 @@
+---
+id: TC-4
+title: What is gone is not selected
+verifies: [C8]
+---
+
+Qt Test, shell.
+
+**Given** a project with one block and a face of it selected.
+**When** the height of the block changes; then its part is deleted; then, with the face selected again, another project with a block of the same ID is opened.
+**Then** the face is still selected after the change, and nothing is selected after the deletion or the opening.
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,2 @@
-**Requirement.** The face, edge or corner point under the pointer lights up in light blue. Close to an edge or point (within 6 px, assumed) that one wins over the face. A click selects exactly what was lit and shows it in blue with a thicker outline. Shift adds or removes; empty space or Esc clears. A double-click takes a chain of tangent edges or the whole body. Dragging a box from left to right takes what lies inside it; from right to left it also takes what it touches. There is one selection for the whole project, shared by the tree, the view, the timeline and all workspaces.
+**Requirement.** The face, edge or corner point under the pointer lights up in light blue. Close to an edge or point (within 6 px, assumed) that one wins over the face. A click selects exactly what was lit and shows it in blue with a thicker outline. Shift adds or removes; empty space or Esc clears. A double-click takes a chain of tangent edges or the whole body. Dragging a box from left to right takes the bodies that lie inside it; from right to left it also takes those it touches. A box never takes single faces or edges. There is one selection for the whole project, shared by the tree, the view, the timeline and all workspaces. What no longer exists is not selected any more.
 
```
