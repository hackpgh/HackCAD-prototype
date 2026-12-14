---
id: TC-3
title: State without colour
verifies: [C5]
---

Qt Test plus greyscale comparison.

**Given** one face that is selected, hovered, previewed, in error and normal in turn.
**When** each is captured and converted to greyscale.
**Then** any two captures differ in outline thickness, line style or icon, not only in grey level.
