---
id: TC-2
title: Tool sets and unknown IDs
verifies: [C6, C7]
---

GoogleTest, core.

**Given** the shipped tool sets, and a copy of `print3d` with the toolbar ID `future.tool` listed twice.
**When** the sets that can be added are requested for each type, and the copy is loaded.
**Then** electronics offers four sets without Electronics; 3D print offers four without 3D print; woodworking and machining offer all five; and the copy loads without `future.tool`, with one log line.
