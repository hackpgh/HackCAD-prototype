---
id: TC-3
title: Cancel and commit
verifies: [C4, C6]
---

GoogleTest.

**Given** a fillet whose evaluation is padded to 80 ms.

**When** 20 previews are requested at 10 ms intervals and the last value is committed.

**Then** at most 3 previews are delivered, the last one among them for the last value; the committed result has the full-quality mesh.
