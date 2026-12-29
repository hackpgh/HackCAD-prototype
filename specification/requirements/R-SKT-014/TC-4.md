---
id: TC-4
title: Count from a parameter
verifies: [C7]
---

Framework: Qt Test, `viewport_sketch_pattern_test` (`theCountComesFromAParameter`).

**Given** the parameter vents = 5 and a slot with a linear pattern.

**When** =vents is typed as the count, and then vents becomes 7.

**Then** the label reads "× 5" and then "× 7", with as many slots.
