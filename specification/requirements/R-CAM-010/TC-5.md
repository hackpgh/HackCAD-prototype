---
id: TC-5
title: Bad settings
verifies: [C2, C3]
---

**Runner.** GoogleTest (core)

**Given** the pocket from TC-1 with a tool that has a 10 mm cutting length.

**When** a stepover of 0% and of 120%, and a depth per pass of 12 mm, are set.

**Then** each is refused, naming the allowed range.
