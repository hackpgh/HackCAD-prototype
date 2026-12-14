---
id: TC-2
title: Size limits
verifies: [C5]
---

GoogleTest.
When a perfboard of 100 × 100 or 1 × 1 holes is created, then it succeeds.
When a perfboard of 0 × 10 or 101 × 10 holes, or a bus-pattern board of 101 columns, is created, then the result is `size_out_of_range` and the project is unchanged.
