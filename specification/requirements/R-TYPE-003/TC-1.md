---
id: TC-1
title: Gridfinity step 1
verifies: [C1, C2, C5]
---

Qt Test, shell (SRC-25#p2, step 1).

**Given** the app started without a file.
**When** "3D print" is clicked, `bit-bins` is typed and "Create" is clicked; then the project is closed.
**Then** "Create" was disabled before the click on the card; the Model workspace opens with the title `bit-bins`, millimetres, no tool sets and no bodies; and the start screen returns after closing.
