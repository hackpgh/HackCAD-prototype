---
id: TC-3
title: Contradiction and repetition
verifies: [C5, C6, C7]
---

**Runner.** GoogleTest (core)

**Given** a carriage on a slider.

**When** a fixed joint that holds it 10 mm away from the line is added, and then a second slider along the same line.

**Then** the first is refused, naming both joints, and nothing moves; the second is accepted as "not needed".
