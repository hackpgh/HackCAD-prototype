---
id: TC-1
title: Over and back under the limit
verifies: [C1, C2, C3, C4]
---

Qt Test.

**Given** a sketch whose rebuild is delayed to 1,100 ms, then 1,200 ms, then 300 ms.

**When** a point is dragged with a pause and released; then it is dragged with a pause three more times.

**Then** the first pause starts a rebuild and the hint appears after it ends. The second drag has no rebuild during its pause, only one on release. After two rebuilds of 300 ms the hint is gone and the next pause starts a rebuild again.
