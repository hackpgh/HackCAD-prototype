---
id: TC-1
title: The harness catches a silent error
verifies: [C3, C4]
---

GoogleTest `corpus.catches_a_wrong_answer_that_claims_to_be_right`.

**Given** a three-model corpus and a resolver that returns the opposite edge as found for one reference.

**When** the corpus runs.

**Then** it fails, and the report names the model, the edit, the step and the two places.
