---
id: TC-5
title: A picture taken another way is not compared
verifies: [C9]
---

**Given** an accepted baseline for `S7.01` whose setup names another graphics device than the run's.
**When** the step runs.
**Then** it passes, lists `S7.01 not comparable` with both setups in its report, keeps its picture, and writes no difference picture.
