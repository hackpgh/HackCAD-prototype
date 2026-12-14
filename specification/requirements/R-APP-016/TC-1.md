---
id: TC-1
title: No state without a hint
verifies: [C1, C3]
---

GoogleTest over the register of tools and workspaces.

**Given** every registered tool with its declared states, and every workspace.
**When** the hint for each is requested.
**Then** each gives one sentence of at most 90 characters, and each tool with a shortcut includes it in its first hint.
