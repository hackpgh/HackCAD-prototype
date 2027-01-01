---
id: TC-5
title: Pins after the board changed its size or place
verifies: [C10, C11, C13, C14]
---

**Runner.** GoogleTest (core)

**Given** a board of 70 x 50 mm with copper on both sides and its job with two registration pins.

**When** the board becomes wider, narrower, higher or lower, is moved, or the job is linked to another board, and the job is made again; and when a pin is typed into the board.

**Then** every pin keeps its distance to the board and to the way of the outline bit, and the job says that the pins moved and that old pin holes are not to be used; pins that are still right stay. A blank with no room for pins refuses the update with the reason. The job with the typed pin gives no file.
