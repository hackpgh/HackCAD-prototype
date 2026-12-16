---
id: TC-4
title: Moved too far, or two equal candidates
verifies: [C7, C12]
---

GoogleTest `resolver.does_not_guess_what_moved_too_far` and `resolver.does_not_choose_between_two_that_are_alike`.

**Given** (a) the plate, with line-3 drawn again 15 mm further back; (b) a 100 × 20 × 5 mm plate with Ø6 holes at X 30, 50 and 70 and a chamfer on the middle one.

**When** (b) the middle circle is deleted; both parts are evaluated.

**Then** (a) the best score is 0.67 and the result is lost, with that edge as first candidate; (b) the edges of both other holes score the same 0.54, the result is lost, and both are returned as candidates.
