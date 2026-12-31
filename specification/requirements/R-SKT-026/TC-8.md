---
id: TC-8
title: The sketch cuts its own edge away
verifies: [C10, C4]
---

Framework: GoogleTest, `sketch_on_body.follows_the_body` and `sketch_on_body.follows_an_earlier_cut`.

**Given** a sketch on a box, tied to two edges at a corner.

**When** a cut made from the sketch takes that corner away, and the box is then made larger.

**Then** the projected edges are still linked and lie on the edges of the larger box.
