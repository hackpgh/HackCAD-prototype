---
id: R-ASM-010
title: Bill of materials by process
status: active
version: 0.2.0
rev: 0
page: REQ.ASM
slot: reqs
order: 10
source: [F-ASM-3.AC3, F-ASM-3.AC4, F-ASM-3.AC5, F-ASM-3.C3, F-ASM-3.C4]
constrained_by: [A-ASM-1, A-DRW-1, A-XCH-1]
design: [SCR-ASM-03.E1, SCR-ASM-03.E2, SCR-ASM-03.E3, SCR-ASM-03.E4, SCR-ASM-03.E5, SCR-ASM-03.S1, SCR-ASM-03.S2, SCR-ASM-01.E6]
requires: [R-ASM-002]
hash: 5a56a9f99086
pins: [specification@0.21.4]
---

C1: A-ASM-1 MUST group parts under Print, Cut, Laser, CNC, Cast and Buy by their process, adding equal parts together across sub-assemblies.
C2: A-ASM-1 MUST leave out reference bodies and parts inserted in Reference mode.
C3: A-ASM-1 MUST list parts without a process first as "Not decided".
C4: A-ASM-1 MUST list cut length for stock parts, and the lengths of belts and cables with their spare.
C5: A-DRW-1 MUST print the list with the cut list on one Letter or A4 page for up to 35 rows at 9 pt or more.
C6: A-DRW-1 MUST repeat the group's heading on further pages.
C7: A-XCH-1 MUST write the same rows as CSV with a header row.
C8: A-XCH-1 MUST write text that begins with =, +, - or @ so that a spreadsheet does not run it as a formula.
C9: A-UI-1 MUST filter the model tree by one or more processes, show how many parts are shown out of how many, and leave the view and the selection unchanged.
V1: The camera slider's list shows the 600 mm rail under Cut, on one page.
<!-- file: TC-1.md -->
---
id: TC-1
title: The camera slider
verifies: [C1, C2, C3, C4]
---

**Runner.** GoogleTest (core)

**Given** the slider with its rail (cut), two end plates (print), motors (bought), a belt and a camera envelope (reference).

**When** the list is made.

**Then** Cut holds one 2040 rail of 600 mm, Print the end plates, Buy two NEMA 17 and 1450 mm of belt, and the envelope is missing.
<!-- file: TC-2.md -->
---
id: TC-2
title: Adding up
verifies: [C1, C2, C3]
---

**Runner.** GoogleTest (core)

**Given** a sub-assembly with 4 screws placed twice, 2 more screws outside it, and a part without a process.

**When** the list is made.

**Then** 10 screws are in one row, and the part is first under "Not decided".
<!-- file: TC-3.md -->
---
id: TC-3
title: Paper and CSV
verifies: [C5, C6, C7, C8]
---

**Runner.** GoogleTest (core)

**Given** 30 rows, 80 rows, and a part named "=1+1".

**When** PDF and CSV are written.

**Then** the first is one page, the second repeats its headings, and the CSV cell is text.
<!-- file: TC-4.md -->
---
id: TC-4
title: Filter
verifies: [C9]
---

**Runner.** Qt Test (shell)

**Given** a tree of 31 parts, 12 of them bought.

**When** the bought chip is clicked, and then print as well.

**Then** "Showing 12 of 31" is shown, then both kinds, and the viewport does not change.
<!-- file: prose.md -->
**Requirement.** The list is worked out from the model whenever it is opened. It says what to print, cut, mill, cast and buy, and how many.

- The assembly solver must group parts under Print, Cut, Laser, CNC, Cast and Buy by their process, adding equal parts together across sub-assemblies.
- The assembly solver must leave out reference bodies and parts inserted in Reference mode, and must list parts without a process first as "Not decided".
- The assembly solver must list cut length for stock parts, and the lengths of belts and cables with their spare.
- The drawing engine must print the list with the cut list on one Letter or A4 page for up to 35 rows at 9 pt or more, and must repeat the group's heading on further pages.
- The importer and exporter must write the same rows as CSV with a header row, and must write text that begins with =, +, - or @ so that a spreadsheet does not run it as a formula.
- The app window must filter the model tree by one or more processes, show how many parts are shown out of how many, and leave the view and the selection unchanged.

**Rationale.** The sources group by how parts are obtained (SRC-27#p24), and one list serves the whole project (SRC-19#p26). The number of rows is assumed.

**Verification.** GoogleTest compares rows; a PDF test counts pages; Qt Test covers the filter. The camera slider's list shows the 600 mm rail under Cut, on one page.
