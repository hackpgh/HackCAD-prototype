---
id: TC-6
title: The last setup stays
verifies: [C9]
---

**Runner.** GoogleTest (core), tests/core/cam/job_test.cpp.

**Given** a job with one setup.

**When** that setup is deleted.

**Then** it is refused with "A job needs at least one setup. Delete the job instead."
