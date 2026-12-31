---
id: TC-6
title: Wrong drill
verifies: [C7, C8, C9]
---

**Runner.** GoogleTest (core)

**Given** a 6.0 mm hole, with an owned 6.35 mm drill and a 3.175 mm flat bit.

**When** the operation is made, and then the difference is accepted.

**Then** the drill is refused with a difference of 0.35 mm, and a helical cut with the flat bit is offered; after it is accepted the operation has a path.
