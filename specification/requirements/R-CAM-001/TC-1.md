---
id: TC-1
title: A two-setup job round-trips
verifies: [C1, C2, C4, C5]
---

**Runner.** GoogleTest (core)

**Given** a job "router-top" on "Shapeoko 3 XL" with setups A (no flip) and B (flip X), and 3 and 2 operations.

**When** the project is saved and reopened.

**Then** both documents are equal field by field, in the same operation order, and the saved file holds no toolpath points.
