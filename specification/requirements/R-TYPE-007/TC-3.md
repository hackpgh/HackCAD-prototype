---
id: TC-3
title: All tools
verifies: [C4]
---

Qt Test, shell.

**Given** a 3D print project with nothing selected.
**When** the chip is clicked and "Show all tools" chosen.
**Then** the number of tools shown equals the number registered, they are grouped by craft, and a tool that needs an edge is marked as not available with its reason.
