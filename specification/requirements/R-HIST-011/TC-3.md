---
id: TC-3
title: Waits for rebuilds
verifies: [C5]
---

GoogleTest.

**Given** 20 steps, of which the bar shows numbers 8 to 14.

**When** a rebuild ends and another starts 5 ms later.

**Then** no picture is begun during the second rebuild; after it, steps 8 to 14 come first.
