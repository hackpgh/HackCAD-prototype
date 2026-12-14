---
id: TC-2
title: A formula row
verifies: [C2, C6]
---

Framework: Qt Test.

**Given** travel = 500 and rail_len = travel + 100, which an extrude uses.

**When** rail_len's row is read, and travel is set to 1000 by leaving the field.

**Then** the row reads rail_len, travel + 100, 600 mm, 1; then 1100 mm, and the extrude is 1100 long.
