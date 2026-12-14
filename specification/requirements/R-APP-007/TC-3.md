---
id: TC-3
title: Cleared when no longer needed
verifies: [C4]
---

GoogleTest, core.

**Given** two open documents with recovery copies and journals.
**When** the first is saved and the second is closed normally with "Don't save".
**Then** neither has a recovery copy or a journal.
