**Requirement.** The face, edge or corner point under the pointer lights up in light blue. Close to an edge or point (within 6 px, assumed) that one wins over the face. On a face so narrow that its two edges would leave no room, each gets a third of the width at most, so the middle third is always the face; beside the face the 6 px stay. A click selects exactly what was lit and shows it in blue with a thicker outline. Shift adds or removes; empty space or Esc clears. A double-click takes a chain of tangent edges or the whole body. Dragging a box from left to right takes the bodies that lie inside it; from right to left it also takes those it touches. A box never takes single faces or edges. There is one selection for the whole project, shared by the tree, the view, the timeline and all workspaces. What no longer exists is not selected any more.

**Rationale.** Every tool starts with a selection, so members must see what they are about to pick (SRC-16#p1).

**Verification.** Qt Test with simulated pointer moves.

**The box moves to Shift + drag (SRC-41).** A plain left drag now orbits (R-VIEW-002.C16), so the selection box is drawn with Shift held. It replaces the selection, as the plain box did, rather than adding to it; a selected sketch is kept by a box that holds no part (R-SKT-047.C8). The developer chose to try this gesture and decide further with testers' feedback.

**No gaps in a face (SRC-45).** A face is drawn as triangles. Looking straight at a face without perspective, a click exactly on the line between two of them used to select nothing. The line belongs to the face like every other point of it (C9).
