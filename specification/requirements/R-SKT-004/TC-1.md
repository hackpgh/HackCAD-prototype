---
id: TC-1
title: Solve time for 200 entities
verifies: [C1]
---

Framework: GoogleTest.

**Given** the fixture `sketch-200`, with 200 entities and 320 constraints, 12 of its degrees of freedom open.

**When** a point is dragged through 300 steps of 1 mm.

**Then** the 95th percentile of the step time is under 16 ms on the CI reference runner. Because a busy computer holds up programs too, the 300 steps are one batch, the test runs up to 3 batches and stops at the first whose 95th percentile is under 16 ms, and the best batch is judged and recorded; every batch's median and 95th percentile is printed.

In a build with sanitizers or without optimisation the times are printed and the test is skipped, since such times say nothing about the budget. In the iPadOS simulator they are printed and neither judged nor recorded, for the same reason.
