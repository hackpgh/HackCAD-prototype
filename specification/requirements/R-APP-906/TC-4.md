---
id: TC-4
title: A later step runs alone
verifies: [C4]
---

**Given** a saved result of a two-step sample tutorial's step 1.
**When** only its step 2 is run with `ctest -R`.
**Then** it opens the saved project, performs step 2 and passes; with the saved result deleted, it replays step 1 first and also passes.
