---
id: TC-2
title: Open, run, ask
verifies: [C1, C4, C5]
---

Qt Test, shell.

**Given** the Drawing workspace with nothing selected.
**When** Ctrl/Cmd+K is pressed, "fillet" is typed and Enter is pressed.
**Then** the result shows F and "Model"; the Model workspace opens; and the hint bar asks for an edge.
