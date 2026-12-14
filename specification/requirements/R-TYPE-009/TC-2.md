---
id: TC-2
title: Folder missing for a while
verifies: [C4]
---

Qt Test, shell, simulated clock.

**Given** Ana's profile folder, unreachable.
**When** she turns guided mode off and sets 150 %; the folder returns, where another computer had set the theme to dark later and guided mode on earlier.
**Then** the app never waited more than 2 s, and the stored result is guided mode off, 150 % and dark.
