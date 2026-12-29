---
id: TC-3
title: Waits for rebuilds
verifies: [C5, V1]
---

Qt Test with the off-screen renderer.

**Given** 20 steps, of which the bar shows numbers 8 to 14.

**When** a rebuild that renews 7 of the pictures ends and another that renews them again starts (a) 5 ms later, (b) as soon as the first of those pictures is drawn.

**Then** no picture is begun during the second rebuild; after it exactly 7 pictures are drawn, none of them from the shapes of the first rebuild; those of steps 8 to 14 come first, then the others in their order.
