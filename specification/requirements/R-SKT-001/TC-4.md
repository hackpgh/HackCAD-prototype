---
id: TC-4
title: Same input, same output
verifies: [C5]
---

Framework: GoogleTest.

**Given** the 40-entity bracket sketch fixture, dragged off by (3, −2) mm.

**When** it is solved 100 times from the same input.

**Then** the 100 results are byte-identical.
