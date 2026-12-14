---
id: TC-2
title: Likeliest first, none repeated
verifies: [C2, C3]
---

Framework: GoogleTest.

**Given** two lines 4° apart, of lengths 30 and 80.

**When** the list is requested, parallel is applied, and it is requested again.

**Then** parallel is first the first time, and absent the second time.
