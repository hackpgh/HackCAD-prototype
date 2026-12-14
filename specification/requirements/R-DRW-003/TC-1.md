---
id: TC-1
title: Automatic cells and overrides
verifies: [C1, C2, C3]
---

GoogleTest.

**Given** a part "Table top" cut from 3/4 in MDF, drawn by "Sam" at 1:4 on the first of two sheets,
**when** the title block is read; then the part is renamed "Router top" after the member typed "MDF, sealed" over the material; then that cell is cleared,
**then** it reads Table top, 3/4 in MDF, 1:4, in, Sam, Sheet 1 of 2; then Router top and MDF, sealed; then 3/4 in MDF. A part without stock has an empty material cell.
