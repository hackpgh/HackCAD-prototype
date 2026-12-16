---
id: TC-2
title: Events carry job and revision
verifies: [C4]
---

GoogleTest `hc_rebuild.events_carry_the_job_and_the_revision`, through the C interface.

**Given** a document at revision 7 with three extrudes.

**When** a parameter that all three use is changed.

**Then** the events are started, three steps finished, and ended, all with the same job number and revision 8.
