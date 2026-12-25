---
id: TC-3
title: Without approval
verifies: [C6, C9]
---

GoogleTest.

**Given** a new space folder without a setting; one whose stored setting is on; and one with a part waiting, in which the setting is then switched off.

**When** a member publishes a part, a template and a sample to each.

**Then** in the first and the third the second member sees them after the next read of the folder; in the second they wait; the part that waited in the third is still a request and can be approved.
