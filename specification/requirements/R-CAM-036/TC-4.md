---
id: TC-4
title: Holes without copper
verifies: [C10, C11]
---

**Runner.** GoogleTest (core)

**Given** a board with a pad and a hole on each side and two 3 mm holes for screws at (5, 25) and (35, 25).

**When** it is imported.

**Then** both screw holes are named with their places and the job can be made; the note says that the holes are not plated, and it is absent when only the top has copper.
