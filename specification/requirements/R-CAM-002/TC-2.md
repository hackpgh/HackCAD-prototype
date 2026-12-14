---
id: TC-2
title: Too large for the machine
verifies: [C5, C6]
---

**Runner.** GoogleTest (core)

**Given** the same machine and a 40 x 15 in blank.

**When** a job is requested.

**Then** it is refused with "40 x 15 in" and "33 x 17 in" in the message; a 16 x 32 in blank (which would fit if turned) is refused too.
