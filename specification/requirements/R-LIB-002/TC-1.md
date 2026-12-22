---
id: TC-1
title: NEMA 17 everywhere
verifies: [C1, C2, C3, C5]
---

Qt Test.

**Given** a Woodworking project, whose shelves do not include Motion, and a NEMA 17 stepper on the Motion shelf of the member's library folder in a temporary folder.

**When** "nema17", "NEMA 17" and "17 stepper" are typed.

**Then** each time the NEMA 17 stepper is in the list, first for the first two, with picture and "Motion"; its details show a source and the reminder.

The rail is `tests/shell/library_rail_test.cpp`; the shell's reading of the library (`src/shell/library_parts.cpp`: parts, refused files, the search over shelves that are not shown, settings of a size and the picture) is `tests/shell/library_parts_test.cpp`.
