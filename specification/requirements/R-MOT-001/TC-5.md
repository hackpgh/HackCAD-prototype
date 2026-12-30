---
id: TC-5
title: Turns and changes
verifies: [C10, C11, C12]
---

**Runner.** GoogleTest (core)

**Given** a gear pair whose pinion states 12 teeth and whose large gear has 36.

**When** the pinion is turned on past a full turn, the part is changed to 18 teeth, and then both joints are deleted.

**Then** the large gear goes on without a jump, nothing moves by the change and the ratio is 2 : 1 from there on, and the link is gone.
