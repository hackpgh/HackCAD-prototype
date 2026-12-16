---
id: TC-4
title: Fifty steps
verifies: [C3, C8]
---

GoogleTest benchmark `rebuild_benchmark.of_a_part_of_50_steps`, on every runner.

**Given** a body of 50 steps, each of which joins a block to it.

**When** it is evaluated 10 times with the cache emptied before each run, then after a change of the first step, then after a change of the last one.

**Then** 50, 50 and 1 steps are computed. The median times are printed and given to the CI benchmarks, which compare them with earlier ones of the same runner. C8 itself is judged only on a runner of the hardware floor, with a limit of 1,000 ms.
