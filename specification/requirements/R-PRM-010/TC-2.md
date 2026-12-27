---
id: TC-2
title: Plywood
verifies: [C2, C4]
---

Framework: GoogleTest.

**Given** the part Side with 3/4 in birch plywood (actual 0.71 in), the part Back with 1/4 in plywood (actual 0.2 in), and a dado width of stock.thickness in each.

**When** both are read, and Side's stock becomes one with an actual thickness of 0.75 in.

**Then** they are 0.71 and 0.2 in, and then 0.75 and 0.2 in.
