---
id: TC-5
title: A source that goes
verifies: [C2, C4, C7]
---

Qt Test, shell.

**Given** a test source with a count and a section of its own, and a reference whose source sketch is deleted.
**When** the owner of the test source is destroyed, and the list is opened.
**Then** the count and the section of the test source are gone without a trace, and the reference reads "Source lost".
