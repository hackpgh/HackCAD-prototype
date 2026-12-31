---
id: TC-1
title: The same number was another cut
verifies: [C1]
---

**Runner.** GoogleTest (core)

**Given** a plate with a hole 6 mm deep, in a blank that is 2 mm thicker above it, and a pocket for the hole.

**When** the depth of 8 mm that the panel shows is typed, and then 5 mm.

**Then** the panel and the list both say 8 mm, and typing it changes nothing, where the same number put into the project as before gives a path 10 mm deep; 5 mm is cut 5 mm below the top of the blank.
