---
id: TC-2
title: Machine limits
verifies: [C3, C4, C5]
---

**Runner.** GoogleTest (core)

**Given** the same bit on a machine with at most 10000 rpm, and then on one with at most 2000 mm/min at 18000 rpm.

**When** Normal is chosen on the first and Fast on the second.

**Then** the first gives 10000 rpm and 1000 mm/min; the second gives 2000 mm/min marked as limited.
