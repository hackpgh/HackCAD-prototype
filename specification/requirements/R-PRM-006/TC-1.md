---
id: TC-1
title: A new name in a dimension
verifies: [C4, C5]
---

Framework: Qt Test.

**Given** a rectangle whose width of 42 is being edited.

**When** =grid and Enter are typed, and then Enter again; then undo is pressed once.

**Then** the question reads "grid is new. Value?" with 42 filled in; grid = 42 exists and drives the width; after the undo there is no grid, and the width is a plain 42.
