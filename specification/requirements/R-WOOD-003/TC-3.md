---
id: TC-3
title: Too large
verifies: [C4, C7]
---

GoogleTest for the size, Qt Test for the missing stock.

**Given** a 48 × 96 sheet with grain along 96, and a project without stock,
**when** parts of 97 × 20, 50 × 60 with the grain along the 60, and 40 × 90 with the grain along the 90 are asked for, and the tool is started in the project without stock,
**then** the first two are refused, naming 96 and 48, the third is made, and the hint bar reads "Pick a stock first".
