---
id: TC-5
title: A sketch step shows its drawing
verifies: [C2, C9]
---

Qt Test with the off-screen renderer.

**Given** a part whose first step is a sketch on the Top plane (a 40 × 20 mm rectangle and a circle) and whose second is an empty sketch on the Front plane.

**When** the pictures are drawn; then a 40 × 20 × 10 mm block and a sketch with a circle on its side are added.

**Then** the first sketch's picture has its shapes in the accent colour; the empty sketch's picture shows its plane and no accent colour; the sketch on the side shows more accent colour than the block's picture; the hover card draws a sketch step too.
