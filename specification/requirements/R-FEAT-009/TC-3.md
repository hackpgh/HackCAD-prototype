---
id: TC-3
title: Red ghost, Enter and Esc
verifies: [C6, C7]
---

Qt Test.

**Given** a box with a 3 mm wall and the Fillet tool on one edge.

**When** 50 is typed and Enter pressed; empty space is clicked; 1 is typed; Esc is pressed.

**Then** the ghost is red with a reason at 50 and no step is made; at 1 it is blue; after Esc history, revision and undo list are as at the start.
