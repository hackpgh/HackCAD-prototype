---
id: TC-1
title: Counts
verifies: [C1, C2, C7]
---

Qt Test, shell.

**Given** a sketch with no references, and then two references and a test source reporting 2 "free" and 0 "unmade".
**When** the viewport is read before and after.
**Then** there is no pill at first, and then one in the lower-right corner reading "2 REF · 2 free".
