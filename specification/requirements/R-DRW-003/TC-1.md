---
id: TC-1
title: Automatic cells and overrides
verifies: [C1, C2, C3]
---

GoogleTest.

**Given** a part "Table top" cut from 3/4 in MDF, drawn by "Sam" at 1:4 on the first of two sheets,
**when** the title block is read; then the part is renamed "Router top" after the member typed "MDF, sealed" over the material; then that cell is cleared,
**then** it reads Table top, 3/4 in MDF, 1:4, in, Sam, Sheet 1 of 2; then Router top and MDF, sealed; then 3/4 in MDF. A part without stock has an empty material cell.

Tested directly in `tests/core/title_block_test.cpp` (the cells from the model, a typed cell kept until it is cleared, the empty material cell, the units and the sheet number) and through sheets in `tests/core/drawing_test.cpp`.
