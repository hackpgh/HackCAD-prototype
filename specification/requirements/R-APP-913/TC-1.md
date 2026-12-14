---
id: TC-1
title: No step is missing
verifies: [C1]
---

**Given** a data file that lists the steps per tutorial: S1 18, S2 23, S3 23, S4 18, S5 18, S6 23 and 2b, S7 16, S8 24, S9 12.
**When** the check compares it with the registered `acceptance.*` cases.
**Then** all 176 entries have a case; with the case `S9.12` removed, the check fails and prints `S9 step 12`.
