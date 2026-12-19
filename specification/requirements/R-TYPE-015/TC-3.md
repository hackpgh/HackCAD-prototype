---
id: TC-3
title: An opened group shows its tools
verifies: [C2, C8]
---

Qt Test, shell.

**Given** an All crafts project with "Show all tools" on, every group shrunk except All crafts, in windows of 1280, 1600 and 1920 px, with tool pictures off and on.
**When** the header of each other group is clicked in turn, starting each time from that state.
**Then** the header reads "▾ ‹group›", the group's first tool is on the bar, every group before it is shrunk wherever one of its tools is still under "More ▾", and the bar keeps its order: no tool on the bar after one in "More ▾".

**Verification.** Qt Test with the shipped tools, also at 200 % and with wide letters.
