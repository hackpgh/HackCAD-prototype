---
id: TC-2
title: No answer
verifies: [C3, C4]
---

**Runner.** GoogleTest (core)

**Given** a conflict check that returns an error.

**When** the job is posted.

**Then** it is refused with "the board could not be checked", and no file is written.
