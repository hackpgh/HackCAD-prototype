---
id: TC-6
title: Through the air, the posted file and the dry run
verifies: [C15, C19, C20]
---

**Runner.** GoogleTest (core)

**Given** a map with all points 1.5 mm high, and a tilted one.

**When** the job is posted, posted as a dry run, and a line of the posted isolation is changed.

**Then** no move through the air touches the copper, the dry run stays above it, and the changed file is refused.
