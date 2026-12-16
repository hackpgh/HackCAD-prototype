---
id: TC-4
title: Coverage of the corpus
verifies: [C7, C8]
---

GoogleTest `corpus.knows_what_it_does_not_cover` over the corpus index, in CI on three systems.

**Given** the index of models, step types and edit kinds.

**When** the check for a release build runs.

**Then** it lists each step type without one of the six edit kinds; for version 1.0 an empty list and at least 200 models are required. The CI configuration runs the corpus job on the three systems.
