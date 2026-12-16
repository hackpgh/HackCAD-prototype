---
id: TC-2
title: The 95% limit
verifies: [C5, C6]
---

GoogleTest `corpus.needs_95_of_100_edits`.

**Given** a corpus of 100 edits of which 5, and then 6, end with a failed step that is expected to be repairable.

**When** it runs twice.

**Then** the first run passes with 95%, the second fails with 94%, and its report shows one more failure than the last accepted run, with its step type.
