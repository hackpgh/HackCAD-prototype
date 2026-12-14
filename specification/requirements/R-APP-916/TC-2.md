---
id: TC-2
title: A read changes nothing
verifies: [C3]
---

**Given** a document with two commands in its log, and a note of its revision and of its queued events.
**When** `hc_query` reads each view three times.
**Then** the revision, the length of the log and the events polled are the same as before.
