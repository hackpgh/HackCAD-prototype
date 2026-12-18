---
id: TC-7
title: What does not go together
verifies: [C9]
---

GoogleTest.

**Given** an 80 × 40 × 10 mm block.

**When** holes are asked for with the size M99; with Custom and no diameter; with neither Through nor a depth; and as a Simple hole with a Modelled thread.

**Then** each is refused with its reason: "The library has no size M99.", "A hole of custom size takes a `diameter`.", "A hole goes `through` or to a `depth`." and "Only a tapped hole for a screw of the library can have a modelled thread."

Test: `hole_test` `refuses_what_does_not_go_together`.
