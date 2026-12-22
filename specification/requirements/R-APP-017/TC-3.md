---
id: TC-3
title: Several failures and unknown ones
verifies: [C6, C7]
---

Qt Test, shell, with an evaluator for the test that makes a 1 mm fillet fail with the text "BRep_API: command not done".

**Given** a plate whose fillet fails that way and two chamfers after it, which do not build.
**When** the coach opens.
**Then** it explains the fillet in plain words, without the technical text, and says "2 more after it"; it offers "Edit" and "Suppress"; and the technical text shows only after "Details" is clicked.
