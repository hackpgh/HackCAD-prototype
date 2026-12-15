---
id: TC-2
title: Unusable tools stay readable
verifies: [C4]
---

Qt Test, shell.

**Given** a 3D print project with nothing selected, in the light theme and then in the dark theme.
**When** the text colour of each tool that cannot be used is read and compared with the toolbar's background, and the pointer pauses on one.
**Then** the colour is the theme's secondary text colour, not the disabled one, with a contrast of at least 4.5:1 in both themes; the tool shows no hover highlight; and its tooltip gives the reason.
