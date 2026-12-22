---
id: TC-1
title: NEMA 17 everywhere
verifies: [C1, C2, C3, C5]
---

Qt Test.

**Given** a Woodworking project, whose shelves do not include Motion, and a NEMA 17 stepper on the Motion shelf of the member's library folder in a temporary folder.

**When** "nema17", "NEMA 17" and "17 stepper" are typed.

**Then** each time the NEMA 17 stepper is in the list, first for the first two, with picture and "Motion"; its details show a source and the reminder.

Coverage note (audit #320): `src/shell/library_parts.cpp`, the shell side of the C API of the library, has no test of its own; `tests/shell/library_rail_test.cpp` reaches it only through the rail.
