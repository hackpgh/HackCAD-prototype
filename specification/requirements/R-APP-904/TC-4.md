---
id: TC-4
title: Libraries come from the cache
verifies: [C5]
---

**Given** a green run, followed by a push that changes only a test.
**When** the second run configures.
**Then** its log shows the cache restored and no library compiled; after a change to the baseline, the key differs and the libraries are built again.
