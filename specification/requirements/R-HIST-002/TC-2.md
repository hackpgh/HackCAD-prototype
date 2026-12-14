---
id: TC-2
title: Events carry job and revision
verifies: [C4]
---

GoogleTest, C interface contract test.

**Given** a document at revision 7 with three steps.

**When** one edit is made.

**Then** the events are started, step 1 to step 3 finished, and ended, all with the same job number and revision 8.
