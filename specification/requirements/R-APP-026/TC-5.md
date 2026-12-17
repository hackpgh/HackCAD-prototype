---
id: TC-5
title: The top row fits the smallest window
verifies: [C2]
---

Qt Test, shell, on the smallest screen (1280 × 800), with the letters widened by the test setting to 100 %, 130 %, 200 % and 300 % of their width.

**Given** a 3D print project, so all five workspace tabs show.
**When** the interface scale is set to 200 %.
**Then** the window is no wider than 1280 px; the tabs, the type chip and the search stay visible, left to right without overlap, each at least 24 × 24 px, and every tab lies inside the tab bar; up to 130 % the search field shows its words and the tabs their whole names; at 300 % the search is an icon whose tooltip names it and the tab names are shortened; the search takes Tab focus, a click on it opens the command search, and a click on a tab switches to it.
