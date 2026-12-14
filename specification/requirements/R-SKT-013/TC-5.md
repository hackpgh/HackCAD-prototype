---
id: TC-5
title: Rules after a trim
verifies: [C7]
---

Framework: Qt Test.

**Given** a horizontal line with an equal rule to another line and a midpoint rule.

**When** its right half is trimmed.

**Then** it is still horizontal, the equal and midpoint rules are gone, and the hint bar reads "2 rules no longer applied and were removed".
