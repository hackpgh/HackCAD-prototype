---
id: TC-3
title: Other parts and readers
verifies: [C5, C7]
---

GoogleTest.

**Given** parts A, B and C; C contains a socket made from A; a step of A fails.

**When** the document is evaluated after edits to A and B.

**Then** B is built with its new value. C keeps its last good shape and is marked not up to date. Asking for the shape of A for export returns the flag and the name of the failed step.
