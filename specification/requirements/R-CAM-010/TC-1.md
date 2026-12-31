---
id: TC-1
title: A rectangular pocket
verifies: [C1, C2, C3, C6]
---

**Runner.** GoogleTest (core)

**Given** a 60 x 40 x 9.525 mm pocket with 5 mm corner radii and a 6.35 mm flat bit.

**When** the path is made with the default stepover and a depth per pass of 3.175 mm.

**Then** there are 3 or more layers of at most 3.175 mm, the stepover is at most 2.54 mm, nothing is cut more than 0.02 mm outside, and the floor is at -9.525 within 0.02 mm.
