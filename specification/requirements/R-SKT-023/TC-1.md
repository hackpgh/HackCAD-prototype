---
id: TC-1
title: The two halves
verifies: [C1, C2, C3, C4]
---

Framework: GoogleTest.

**Given** a rectangle split by a construction line, with halves dimensioned 30 and 30, and ten unrelated rules.

**When** a width of 50 is added.

**Then** the result is `conflict`, the set is exactly the two half dimensions, the sentence is "Width is 50, but the two halves are 30 + 30 = 60", and the document hash is unchanged.
