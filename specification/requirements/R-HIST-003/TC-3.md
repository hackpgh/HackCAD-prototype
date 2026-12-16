---
id: TC-3
title: Other bodies and readers
verifies: [C5, C7]
---

GoogleTest `eval.a_failure_stays_with_those_that_need_it` and `hc_rebuild.a_failure_is_told_with_the_last_good_shape`.

**Given** bodies A, B and C; C contains a socket made from A; a step of A fails.

**When** all are evaluated after edits to A and B.

**Then** B is built with its new value. C keeps its last good shape and is marked not up to date. The results and the view `rebuild` of the C interface give the flag and the name of the failed step.
