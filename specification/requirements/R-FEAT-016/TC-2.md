---
id: TC-2
title: Countersink is flush
verifies: [C4]
---

GoogleTest.

**Given** a #10 flat-head screw with its head diameter from the table.

**When** a countersunk hole is made.

**Then** the cone has the head's diameter at the surface (± 0.01 mm) and the screw's angle of 82°.

Test: `hole_test` `countersink`.
