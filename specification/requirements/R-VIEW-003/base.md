---
id: R-VIEW-003
title: Highlight and select
status: active
version: 0.2.0
rev: 0
page: REQ.VIEW
slot: reqs
order: 3
source: [F-VIEW-1.AC2, F-VIEW-1.C3, SRC-16#p5, SRC-16#p6, SRC-16#p8]
constrained_by: [A-REND-1, A-UI-1]
design: [SCR-SHELL-06.I5, UXR-SHELL-002.C1, UXR-SHELL-002.C2]
requires: [R-VIEW-001]
hash: 4ae3626a3b6d
---

C1: A-REND-1 MUST find the face, edge or vertex under the pointer, preferring a vertex and then an edge within 6 px over a face.
C2: A-UI-1 MUST highlight that item in light blue with a thin outline within 50 ms of the pointer stopping.
C3: A-UI-1 MUST select on click exactly the highlighted item, replacing the selection, and show it in blue with a thicker outline.
C4: A-UI-1 MUST add or remove an item with Shift+click, and clear the selection with a click on empty space or Esc.
C5: A-UI-1 MUST select with a double-click the chain of tangent edges of an edge, or the whole body of a face.
C6: A-UI-1 MUST select with a drag from left to right the items entirely inside the box, and from right to left also those it crosses.
C7: A-UI-1 MUST keep one selection for the document that tree, viewport, timeline and all workspaces share.
V1: What is highlighted before a click is what is selected after it.
<!-- file: TC-1.md -->
---
id: TC-1
title: Lit is picked
verifies: [C1, C2, C3]
---

Qt Test, shell.

**Given** a 40 mm box in the isometric view with its edges about 300 px long.
**When** the pointer moves to 200 points on a grid over the box, with a click at each.
**Then** the highlighted item equals the selected one at every point; points within 6 px of an edge give that edge; and each highlight came within 50 ms.
<!-- file: TC-2.md -->
---
id: TC-2
title: Add, clear, chain, body
verifies: [C4, C5]
---

Qt Test, shell.

**Given** a box with all four vertical edges filleted.
**When** two faces are clicked with Shift, one is clicked again with Shift, empty space is clicked, a top edge is double-clicked, and then a face is double-clicked.
**Then** the selection holds 2 faces, 1 face, nothing, the 8 edges of the top outline, and then the body.
<!-- file: TC-3.md -->
---
id: TC-3
title: Boxes and sharing
verifies: [C6, C7]
---

Qt Test, shell.

**Given** two boxes side by side in front view.
**When** a box is dragged around the left one and half of the right one, first left to right and then right to left; then the left body is clicked in the tree.
**Then** the selection is the left body; then both; and the click in the tree lights the same body in the viewport and in the Assembly workspace.
<!-- file: prose.md -->
**Requirement.** The face, edge or corner point under the pointer lights up in light blue. Close to an edge or point (within 6 px, assumed) that one wins over the face. A click selects exactly what was lit and shows it in blue with a thicker outline. Shift adds or removes; empty space or Esc clears. A double-click takes a chain of tangent edges or the whole body. Dragging a box from left to right takes what lies inside it; from right to left it also takes what it touches. There is one selection for the whole project, shared by the tree, the view, the timeline and all workspaces.

**Rationale.** Every tool starts with a selection, so members must see what they are about to pick (SRC-16#p1).

**Verification.** Qt Test with simulated pointer moves.
