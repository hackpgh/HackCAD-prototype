---
id: TC-3
title: Reference bodies and recomputing
verifies: [C5, C7]
---

GoogleTest.

**Given** an assembly of block A and a ref body B with two sheets, one of A and one of both,
**when** the sheets are made, then A is changed,
**then** B is on neither sheet, and the count of computed views rises only by the views that contain A.
