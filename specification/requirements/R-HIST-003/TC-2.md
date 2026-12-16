---
id: TC-2
title: Tolerance retries
verifies: [C3, C11]
---

GoogleTest `eval.tries_a_wider_tolerance`.

**Given** an operation that fails at the standard tolerance and at 1e-5 mm and succeeds at 1e-4 mm.

**When** it runs through the retry that join, cut and intersect use, and a step reports that tolerance.

**Then** three attempts are made, the step is built, and its report names 1e-4 mm. An empty result is not tried again.
