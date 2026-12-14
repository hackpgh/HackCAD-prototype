---
id: TC-5
title: Tap feed
verifies: [C5, C6]
---

**Runner.** GoogleTest (core)

**Given** M5 x 0.8 at 300 rpm on a machine that can tap.

**When** the operation is read.

**Then** the feed is 240 mm/min, and editing it separately is refused.
