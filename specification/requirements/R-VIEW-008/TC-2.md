---
id: TC-2
title: Follows and ends
verifies: [C3, C4, C6]
---

Qt Test, shell.

**Given** the panel selected.
**When** the view is turned to the back; the panel is clicked through the apron and dragged; the view is moved back and forth by 0.5° around the angle where the apron just covers the panel; and then empty space is clicked.
**Then** from the back only the back apron is faded; the panel moves, not the apron; the apron changes state at most once per second; and at the end every part is as before. The same holds in Model and in Assembly; Motion is not built yet.
