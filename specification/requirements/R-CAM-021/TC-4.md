---
id: TC-4
title: Controls
verifies: [C4, C5]
---

**Runner.** Qt Test (shell)

**Given** a simulated job with reduced motion on.

**When** Play is pressed, and the arrow keys and Page Down are used on the scrubber.

**Then** playback moves in steps, an arrow moves by 1 s, and Page Down goes to the next operation.
