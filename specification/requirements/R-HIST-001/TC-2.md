---
id: TC-2
title: Suppressed steps and other bodies
verifies: [C4, C5]
---

GoogleTest `eval.a_suppressed_step_passes_on_what_it_gets`.

**Given** the body of TC-1 and a body of a second part B with one extrude, in one plan.

**When** Shell 3 is suppressed and the plan is evaluated.

**Then** the final shape has the key of Fillet 2, its volume equals the volume after Fillet 2, and no step of B is evaluated.
