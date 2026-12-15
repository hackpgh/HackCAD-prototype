---
id: R-TYPE-004.CR-1
target: R-TYPE-004
kind: correction
version: 0.8.10
date: 2026-12-15
issue: "#157"
summary: "as built (#157): the width below which the side panels become rails grows with the interface scale"
from: 208d4e81508a
to: f233d435f71c
---

## Clauses

@ C3 edit
~ A-UI-1 MUST work from a window of 1280 × 800, and collapse the side panels to icon rails when the window is narrower than 1440 [-px.-]{+px times the interface scale.+}

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,2 @@
-**Requirement.** A project has one window with twelve regions: workspace tabs, project type chip, command search, context toolbar, model tree, library rail, viewport, view cube, properties panel, hint bar, history timeline and status bar. What to do is on top, what exists is on the left, the model is in the middle, what is being changed is on the right, and what happened is along the bottom. The regions are in the same place in every workspace; only their contents change. The smallest window is 1280 × 800. Below 1440 px the side panels become icon rails that open over the view. Window size and panel widths are remembered per member, and a window is never left outside the visible screens. Every control has a fixed object name for the test scripts. The window answers a click or key within 0.1 seconds, even while geometry is being built (limit assumed).
+**Requirement.** A project has one window with twelve regions: workspace tabs, project type chip, command search, context toolbar, model tree, library rail, viewport, view cube, properties panel, hint bar, history timeline and status bar. What to do is on top, what exists is on the left, the model is in the middle, what is being changed is on the right, and what happened is along the bottom. The regions are in the same place in every workspace; only their contents change. The smallest window is 1280 × 800. Below 1440 px, times the interface scale, the side panels become icon rails that open over the view. Window size and panel widths are remembered per member, and a window is never left outside the visible screens. Every control has a fixed object name for the test scripts. The window answers a click or key within 0.1 seconds, even while geometry is being built (limit assumed).
 
```
