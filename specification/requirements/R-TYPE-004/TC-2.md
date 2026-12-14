---
id: TC-2
title: Narrow window and memory
verifies: [C3, C5]
---

Qt Test, shell.

**Given** a window of 1600 × 1000 with the tree widened to 320 px.
**When** it is resized to 1300 × 800; then back; the app is restarted; and it is started once more with a stored position outside the screen.
**Then** at 1300 px both side panels are icon rails and the viewport is at least 900 px wide; an icon opens its panel over the viewport; after the restart the tree is 320 px wide; and the last window is fully visible.
