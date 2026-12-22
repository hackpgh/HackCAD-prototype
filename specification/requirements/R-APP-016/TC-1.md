---
id: TC-1
title: No state without a hint
verifies: [C1, C3]
---

Qt Test over the register of tools and the workspaces (hints_test).

**Given** every built tool of the register, started with nothing selected, and every workspace with no tool active, in a project with a part and in an empty one.
**When** the hint bar is read for each.
**Then** each gives one sentence of at most 90 characters (what follows " · " counts as part of it), and the hint of each tool with a shortcut includes it after " · ".
