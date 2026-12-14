---
id: TC-1
title: Switcher
verifies: [C1, C2]
---

Qt Test, shell (SRC-27#p2, step 1).

**Given** the project `cam-slider` with Motion and Electronics, and another with no sets.
**When** "Electronics" is clicked in the switcher, and then "Model".
**Then** the first project shows "Model · Motion · Electronics"; the tools and shelves change to the Electronics ones and back; the Model tab stays current; and the second project has no switcher.
