---
id: TC-1
title: The camera slider
verifies: [C1, C2]
---

Framework: GoogleTest.

**Given** the list rail_len = travel + 100, belt = rail_len * 2, travel = 500, plate = 8, in that order.

**When** travel becomes 1000.

**Then** rail_len is 1100 and belt 2200, and the evaluated set is {travel, rail_len, belt}.
