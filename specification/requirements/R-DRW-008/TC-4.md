---
id: TC-4
title: One table for a flat view
verifies: [C8]
---

GoogleTest, `tests/core/hole_table_test.cpp` (`HoleTable.whichHolesFaceAView`).

**Given** a plate whose top view has a hole table,
**when** a second table is asked for that view, and the view is then removed,
**then** the second is refused with "This view has a hole table already" and the table goes with the view. The refusal for a section, a detail and an isometric view has no test yet.
