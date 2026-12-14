---
id: TC-2
title: Tolerance retries
verifies: [C3]
---

GoogleTest.

**Given** a kernel adapter that fails a boolean at the standard tolerance and at 1e-5 mm and succeeds at 1e-4 mm.

**When** a join step is evaluated.

**Then** three attempts are made, the step is built, and the log names the tolerance used.
