---
id: TC-5
title: Two sides and the zero
verifies: [C13, C14]
---

**Runner.** GoogleTest (core)

**Given** a job with isolation on both sides; machines in mm, in inch, with a Z axis that counts down and with a scale; a job with Z zero at the bottom of the blank.

**When** heights are measured on the first side, loaded on the second, and posted on each machine.

**Then** the second side has none of its own until it is measured, a file of the other side is refused, every machine cuts the same depth below the copper, and the job with its zero at the bottom gets no height map.
