---
id: TC-3
title: Every theme, and without colour
verifies: [C3, C6]
---

Framework: Qt Test.

**Given** the sketch of TC-1, plus a pair of rules in conflict, in each of the app's themes.

**When** the parallel rule's row is hovered and the view is captured.

**Then** the highlighted edges have a contrast of at least 3:1 against the canvas background in each theme; the conflicting rules' glyphs and geometry are at full strength; in the capture turned to greyscale, the mean luminance difference between the highlighted edges and the dimmed ones is at least twice that between the same edges without the hover.
