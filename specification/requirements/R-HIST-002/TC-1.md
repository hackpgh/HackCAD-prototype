---
id: TC-1
title: Fifty quick edits
verifies: [C1, C2, C3, C5]
---

GoogleTest `eval_worker.fifty_quick_edits_give_one_result` and `eval_worker.an_outdated_result_is_dropped`.

**Given** a body of 20 steps whose first step is held by the test.

**When** its first dimension is changed 50 times, from 10.1 to 15.0 mm, and the step is then let go.

**Then** every request returns while the step is held, only one rebuild is published, its first dimension is 15.0 mm, and all earlier jobs are reported as cancelled. A job that ended but was not taken over before the next edit is dropped as well.
