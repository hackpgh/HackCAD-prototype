---
id: R-WOOD-016
title: Cut list
status: active
version: 0.2.0
rev: 0
page: REQ.WOOD
slot: reqs
order: 16
source: [F-WOOD-7.C1, F-WOOD-7.AC1, F-WOOD-7.AC6, F-WOOD-2.AC3]
constrained_by: [A-WOOD-1, A-UI-1, A-XCH-1, M-STOCK-1]
design: [SCR-WOOD-08.E1, SCR-WOOD-08.E3, SCR-WOOD-08.E8, SCR-WOOD-08.S1, SCR-WOOD-08.S3, SCR-WOOD-08.I1, SCR-WOOD-08.I2, SCR-WOOD-08.I3, SCR-WOOD-08.A1]
requires: [R-WOOD-003, R-WOOD-007, R-FAB-002]
hash: 93fc9555a94d
pins: [specification@0.21.1]
---

C1: A-WOOD-1 MUST derive the cut list from the parts with the process cut each time it is needed, and never store it.
C2: A-WOOD-1 MUST group rows by stock and join parts with the same stock, size and grain into one row with a quantity, named after the first and counting as in "Leg × 4".
C3: A-WOOD-1 MUST give each row part, quantity, thickness, width, length, grain and notes, sorted by thickness, width and length from large to small, length being along the grain.
C4: A-WOOD-1 MUST add 1/4 in to the thickness and 1 in to the length as rough sizes on request, for rough boards only.
C5: A-WOOD-1 MUST list a part without stock in a group of its own with "Pick a stock".
C6: A-XCH-1 MUST write the list as CSV in UTF-8 with a header row, one row per line, quoted where needed, and sizes both as fractions and as decimals.
C7: A-UI-1 MUST select the parts of a row when it is clicked, and the row when a part is selected.
V1: The tutorials' tables give the expected rows, rough sizes and CSV, and follow the model.
<!-- file: TC-1.md -->
---
id: TC-1
title: Router table and coffee table
verifies: [C1, C2, C3]
---

GoogleTest.

**Given** the router table top, and the coffee table's frame with four legs,
**when** the lists are made, and top_l then grows by 4 in,
**then** the first has one row, Table top, 1, 3/4, 14, 20, under 3/4 in MDF; the second has Leg × 4 at 2 1/4 × 2 1/4 × 18 1/4 and the long aprons × 2 at 39 1/2, which become 43 1/2 without further action.
<!-- file: TC-2.md -->
---
id: TC-2
title: Rough sizes and missing stock
verifies: [C4, C5]
---

GoogleTest.

**Given** a 3/4 × 5 1/2 × 44 board from walnut 4/4, a plywood part 10 × 20, and a cut body without stock,
**when** Rough sizes is on,
**then** the rows read 1 × 5 1/2 × 45, the plywood part unchanged, and the last one under "Pick a stock".
<!-- file: TC-3.md -->
---
id: TC-3
title: CSV
verifies: [C6]
---

GoogleTest.

**Given** a part named `Shelf, "upper"`, 0.71 × 10 × 24 1/2 in,
**when** saved as CSV and read by a standard CSV reader,
**then** there is a header and one row with that exact name, length `24 1/2` and 24.5, and thickness `23/32` and 0.71.
<!-- file: TC-4.md -->
---
id: TC-4
title: Row and part
verifies: [C7]
---

Qt Test.

**Given** the legs' row,
**when** it is clicked, and then one apron is clicked in the view,
**then** four legs are selected, and then the aprons' row.
<!-- file: prose.md -->
**Requirement.** The cut list is worked out from the parts each time, so it is never out of date. Parts are grouped by stock; equal ones share a row with a quantity, such as "Leg × 4". Each row has the part, quantity, thickness, width, length (along the grain), grain and notes, with the largest parts first. "Rough sizes" adds 1/4 in of thickness and 1 in of length for milling, for rough boards only. A part that has no stock yet is listed apart with "Pick a stock". Clicking a row selects its parts in the model, and the reverse. The list can be saved as CSV, with sizes as fractions and as decimals.

**Rationale.** The extra for milling is from SRC-26#p17; it does not apply to plywood or ready boards, which is an assumption. SRC-15#p47 says the cut list is never stored.

**Verification.** GoogleTest on the tutorials' parts; Qt Test for selection.
