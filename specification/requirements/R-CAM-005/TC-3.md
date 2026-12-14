---
id: TC-3
title: Working offline
verifies: [C5, C6, C7]
---

**Runner.** Qt Test (shell)

**Given** a space library with 12 bits that has been read once.

**When** its folder becomes unreachable and the tool library is opened.

**Then** the 12 bits are listed first with drawers, marked with the date of the copy.
