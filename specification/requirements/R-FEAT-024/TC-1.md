---
id: TC-1
title: Rail socket
verifies: [C1, C2]
---

GoogleTest.

**Given** a 20 × 40 V-slot rail that ends inside an 80 × 60 × 20 mm block, printer.slip = 0.2.

**When** a 10 mm deep socket with Slip is cut.

**Then** the distance between rail and pocket is 0.2 mm (± 0.005) at 100 points round the outline, the pocket is 10 mm deep, and no core stands in the rail's centre hole.
