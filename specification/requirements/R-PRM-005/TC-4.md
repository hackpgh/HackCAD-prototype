---
id: TC-4
title: Empty, and removing a group
verifies: [C9, C10]
---

Framework: Qt Test.

**Given** an empty project, and the Gridfinity project.

**When** the panel opens in the first; the group System is removed in the second.

**Then** the first reads "No named values yet · Add your main sizes first, like width or wall"; in the second grid and unit_h still exist, ungrouped.
