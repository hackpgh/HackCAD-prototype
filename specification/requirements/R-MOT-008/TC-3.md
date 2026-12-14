---
id: TC-3
title: Scrubber
verifies: [C3, C11, C12]
---

**Runner.** Qt Test (shell)

**Given** the study of TC-2 with two curves, and reduced motion on.

**When** the scrubber is moved to 0.25 s, and Play is pressed.

**Then** the crank is at 90 degrees, the cursor is at 0.25 s, playback goes in steps, and the two curves differ in line style and label.
