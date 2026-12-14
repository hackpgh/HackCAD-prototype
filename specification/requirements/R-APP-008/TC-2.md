---
id: TC-2
title: Damaged journal
verifies: [C3]
---

GoogleTest, core.

**Given** a journal of 20 entries, once with the last entry cut in half, and once with entry 15 changed to refer to a feature that does not exist.
**When** each is recovered.
**Then** the first gives the document after 19 entries and reports none left out; the second gives the document after 14 and reports 6 left out.
