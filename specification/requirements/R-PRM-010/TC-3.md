---
id: TC-3
title: Set a rail's length
verifies: [C5]
---

Framework: GoogleTest.

**Given** a library part "rail" with the exposed setting length, and rail_len = travel + 100 with travel = 500.

**When** rail.length is set to =rail_len; then the project formula half = rail.length / 2 is added; then travel becomes 1000.

**Then** the rail is 600 and half 300; then 1100 and 550.
