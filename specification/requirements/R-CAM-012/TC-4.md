---
id: TC-4
title: A failed path is not reused
verifies: [C6, C7]
---

**Runner.** GoogleTest (core)

**Given** a pocket with a valid path.

**When** its width is reduced to 5 mm with a 6.35 mm bit.

**Then** the operation is a problem, it has no path, and posting is refused.
