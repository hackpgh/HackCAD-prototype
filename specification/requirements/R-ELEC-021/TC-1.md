---
id: TC-1
title: Same items, new places
verifies: [C2, C3, C4, C5]
---

GoogleTest.
Given a linked board with a joint on hole H2 and a case opening at USB-C connector J1, when a version is loaded in which J1 and U3 moved 4 mm to the right and hole H5 is new, then the report says 2 parts moved and 1 hole added, the joint is still on H2, and the opening has moved 4.00 ± 0.01 mm.
When the same file is loaded again, then nothing is rebuilt.
Given the same two versions as STEP, then all holes keep their IDs.
