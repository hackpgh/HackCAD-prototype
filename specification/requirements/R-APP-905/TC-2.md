---
id: TC-2
title: Reports inform and do not block
verifies: [C2, C3, C4]
---

**Given** a trial branch that adds an untested, uncommented function `core::untested()` of 200 lines to the core.
**When** CI runs.
**Then** the workflow is green, the summary shows the coverage percentage beside `target 85%`, and the comment report lists `core::untested`.
