---
id: TC-3
title: The chosen printer is kept and can be undone
verifies: [C5, C6]
---

Qt Test.

**Given** a new 3D print project without a printer,
**when** the test opens the picker, reads the cards, chooses "Prusa MK4", saves, closes and opens the project,
**then** the cards read "250 × 210 × 220 mm · 1 slot" and "256 × 256 × 256 mm · 4 slots", the project has the MK4, and Undo directly after choosing leaves it with none.
