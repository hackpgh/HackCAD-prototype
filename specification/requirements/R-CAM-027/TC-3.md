---
id: TC-3
title: No room to raise
verifies: [C10, C11]
---

**Runner.** GoogleTest (core)

**Given** a job with a 40 mm deep cut and clamps of 25 mm on a machine with 76 mm of Z travel, whose real job needs 75 mm and fits.

**When** it is posted as a dry run.

**Then** it is refused with the needed 110 mm and the available 76 mm, and neither the dry run nor the real job is written.
