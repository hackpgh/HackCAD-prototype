**Requirement.** The face, edge or corner point under the pointer lights up in light blue. Close to an edge or point (within 6 px, assumed) that one wins over the face. A click selects exactly what was lit and shows it in blue with a thicker outline. Shift adds or removes; empty space or Esc clears. A double-click takes a chain of tangent edges or the whole body. Dragging a box from left to right takes what lies inside it; from right to left it also takes what it touches. There is one selection for the whole project, shared by the tree, the view, the timeline and all workspaces.

**Rationale.** Every tool starts with a selection, so members must see what they are about to pick (SRC-16#p1).

**Verification.** Qt Test with simulated pointer moves.
