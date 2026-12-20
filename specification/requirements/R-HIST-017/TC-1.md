---
id: TC-1
title: Over and back under the limit
verifies: [C1, C2, C3, C4]
---

Qt Test.

**Given** Sketch 2 of the block of R-HIST-016 TC-1 open, with a pocket delayed to 1,100 ms, then 1,200 ms, then 300 ms.

**When** a corner is dragged with a pause and released; then it is dragged with a pause and released three more times; then it is dragged to a pause; then, slow again, the sketch is closed and opened again.

**Then** the first pause starts a rebuild and the hint appears after it ends. The next drag has no rebuild during its pause, only one on release. After two rebuilds of 300 ms the hint is gone and the next pause starts a rebuild again. The sketch opened again starts with pauses.
