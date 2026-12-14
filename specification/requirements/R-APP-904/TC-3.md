---
id: TC-3
title: Our warnings fail, library warnings do not
verifies: [C3, C7]
---

**Given** the test `build.warnings`, which compiles with HackCAD's warning options one source file that has an unused variable, and another that includes a library header with an unused variable in it.
**When** ctest runs it in the three build jobs.
**Then** on all three systems the first file does not compile and the message names `-Wunused-variable`; the second compiles.
