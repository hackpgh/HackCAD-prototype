---
id: TC-4
title: Fillet keeps the corner
verifies: [C5, C6]
---

Framework: GoogleTest.

**Given** a 100 × 60 rectangle with a width dimension from corner to corner.

**When** one corner of that width gets a fillet of 8.

**Then** there is an arc of radius 8 tangent to both sides, with a radius dimension of 8, and the width is still 100 to the construction point.
