---
id: TC-5
title: The step opened again
verifies: [C8]
---

Qt Test. Automated: shell test `viewport_stock_cut_test.aCutOpenedAgain`; the saw kept on the step is not tested.

**Given** a part cut 10 in * 2 by 14 in with its grain along the length,
**when** its step is opened again, the grain is set along the width and the change is accepted,
**then** the fields show what was typed, the change applies, and the part's finished length is still 20 in.
