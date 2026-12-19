---
id: TC-3
title: Boxes and sharing
verifies: [C6, C7]
---

Qt Test, shell.

**Given** two boxes side by side in front view.
**When** a box is dragged with Shift held around the left one and half of the right one, first left to right and then right to left; then the same drag is made without Shift; then the left body is clicked in the tree.
**Then** the selection is the left body; then both; the drag without Shift draws no box, orbits and leaves both selected; and the click in the tree lights the same body in the viewport and in the Assembly workspace.
