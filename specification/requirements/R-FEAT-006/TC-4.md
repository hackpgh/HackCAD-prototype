---
id: TC-4
title: Too tight
verifies: [C6]
---

GoogleTest.

**Given** Ø10 on a path with an arc of 3 mm radius; a path that leaves the picked face without a smooth neighbour.

**When** both are swept.

**Then** the codes are path_too_tight and path_leaves_face, each with the position.
