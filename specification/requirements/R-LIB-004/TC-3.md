---
id: TC-3
title: Settings by parameter
verifies: [C5]
---

GoogleTest.

**Given** a 2040 rail with the length =rail_len (600).

**When** rail_len becomes 750; the locked width is set by a command.

**Then** the rail is 750 mm long; the second is refused as locked.
