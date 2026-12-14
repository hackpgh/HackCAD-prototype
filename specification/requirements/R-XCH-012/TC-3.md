---
id: TC-3
title: Outlines that cannot be cut
verifies: [C6, C7]
---

GoogleTest, core.

**Given** a part with a 0.15 mm wide slot and a kerf of 0.2 mm; and a sketch with two identical circles on top of each other.
**When** each is exported.
**Then** the first is refused, naming the slot and 0.15 mm, and succeeds once the slot is left out; the second reports one duplicate.
