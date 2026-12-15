---
id: TC-5
title: Speed
verifies: [C6]
---

Framework: GoogleTest.

**Given** 500 parameters in chains of ten.

**When** the first of each chain is changed, 100 times.

**Then** the 95th percentile of the evaluation time is under 5 ms on the CI reference runner. Because a busy computer holds up programs too, the 100 changes are one batch, the test runs up to 5 batches and stops at the first whose 95th percentile is under 5 ms, and the best batch is judged; every batch's median and 95th percentile is printed. An evaluation slowed on purpose by 6 ms has to fail in each of 3 batches. In the iPadOS simulator the times are printed and not judged.
