---
id: TC-3
title: Several failures and unknown ones
verifies: [C6, C7]
---

Qt Test, shell, with a test feature that fails with the text "BRep_API: command not done".

**Given** a history where the test feature fails and two later features depend on it.
**When** the coach opens.
**Then** it explains the test feature and says "2 more after it"; it offers "Edit" and "Suppress"; and the technical text shows only after "Details" is clicked.
