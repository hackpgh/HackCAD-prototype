---
id: TC-2
title: Travel changes
verifies: [C4, C5]
---

**Runner.** GoogleTest (core)

**Given** the carriage at 500 mm.

**When** travel is set to 700, the carriage is dragged to its end, and travel is set to 300.

**Then** the end is 700, and then the carriage moves to 300 and a notice says so.
