---
id: TC-1
title: Only the changed step and later ones are evaluated
verifies: [C1, C3]
---

GoogleTest `eval.computes_only_the_changed_step_and_those_after_it`. Fillet and shell are steps of the test, which do with booleans what is needed, until the real ones exist.

**Given** a body with Extrude 1 (a block of 40 × 30 × 10 mm), Fillet 2 (2 mm) and Shell 3 (1 mm), evaluated once.

**When** the value of Fillet 2 is set to 3 mm and the body is evaluated; then it is set back to 2 mm and evaluated again.

**Then** the first evaluation runs Fillet 2 and Shell 3 only. The second runs no step at all, and the result equals the first one.
