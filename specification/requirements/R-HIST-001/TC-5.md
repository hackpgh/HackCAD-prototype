---
id: TC-5
title: What the key covers
verifies: [C2, C9]
---

GoogleTest `eval_key.is_sha_256`, `eval_key.covers_what_a_step_depends_on` and `eval.failures_are_kept`.

**Given** a step with values, references, a body and another body that it uses.

**When** its type, the version of its type, a value, a reference, the ID its faces are named after or the key of an input changes, one at a time; and when only its name changes.

**Then** every change but that of the name gives another key. A step that failed is not computed again while its key is the same.
