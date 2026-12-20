---
id: TC-7
title: A sketch or projected edge waits for a person
verifies: [C15]
---

Framework: GoogleTest (repair.a_step_with_its_own_state_does_not_follow_a_likely_match).

**Given** a sketch on a side face of extrude-1 whose reference is renamed so that the match is likely, and, in a second document, a sketch with a projected edge whose source name is renamed the same way.

**When** the block under them is made longer, a part is added, and the model rebuilds.

**Then** the sketch's plane and parameters equal what they were before, within 1e-9 mm, and it is still among the references waiting for a person; the projected edge keeps its form and its old edge, with state likely.
