---
id: TC-1
title: Nothing is cut off
verifies: [C1, C2, C7]
---

Qt Test, shell.

**Given** a 1280 × 800 window and a project with each workspace in use.
**When** the scale is set to 100, 125, 150, 175 and 200 % and each screen and dialog is opened.
**Then** the change shows without a restart; no label's text is wider than its box; every control is inside the window or inside a scroll area; and no clickable control is smaller than 24 × 24 px at 100 %.
