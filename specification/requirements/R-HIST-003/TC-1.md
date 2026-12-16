---
id: TC-1
title: Each step fails in turn
verifies: [C1, C2, C4, C6, C8]
---

GoogleTest `eval.a_failed_step_keeps_the_last_good_shape`, with steps that fail on request, and `eval.every_fault_becomes_a_failure`.

**Given** a body with ten steps, built to the end with volume V0.

**When** step k is made to fail after an edit of step 1, for k = 2 to 10.

**Then** step k is failed, steps k + 1 to 10 are not built, steps 1 to k − 1 are built or check, the shape for display still has volume V0, and the document is byte for byte the one after the edit.
