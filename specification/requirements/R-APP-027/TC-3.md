---
id: TC-3
title: Gaps and stored data
verifies: [C3, C6]
---

Qt Test, shell: `translation_test`.

**Given** a catalogue with 50 % of the entries removed, in a language with a decimal comma.
**When** a project with the parameter `wall = 2.4` and the feature "Extrude 1" is created in it, saved and opened in English.
**Then** the missing texts show in English; the document text equals one saved in English; and `wall` is 2.4.
