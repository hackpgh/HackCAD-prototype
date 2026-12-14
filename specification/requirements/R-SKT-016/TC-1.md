---
id: TC-1
title: Blue becomes black
verifies: [C1, C4, C5]
---

Framework: Qt Test.

**Given** a rectangle drawn with the mouse.

**When** its width and height are typed, and Lock position is applied.

**Then** the four edges have the state `free` with open handles before, and `defined` with solid handles in the first frame after the last solve; the solver was called once per edit.
