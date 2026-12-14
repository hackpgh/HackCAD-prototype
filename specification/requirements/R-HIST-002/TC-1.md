---
id: TC-1
title: Fifty quick edits
verifies: [C1, C2, C3, C5]
---

GoogleTest.

**Given** a part of 20 steps where each step is padded to take 20 ms.

**When** the first dimension is changed 50 times at 10 ms intervals, from 10.1 to 15.0 mm.

**Then** each request returns in under 5 ms, only one rebuild is published, its first dimension is 15.0 mm, and all earlier jobs are reported as cancelled.
