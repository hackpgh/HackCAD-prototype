---
id: TC-2
title: Generated pictures
verifies: [C2, C3]
---

CI script.

**Given** a clean build.
**When** the picture step runs twice.
**Then** every tool marked as solid has a rendered image with at least 1 % orange pixels in its "after" half; the two runs give identical files on the same system; and every other tool has an SVG from the repository.
