---
id: R-WOOD-018
title: Sheet layout
status: active
version: 0.2.0
rev: 0
page: REQ.WOOD
slot: reqs
order: 18
source: [F-WOOD-7.C5, F-WOOD-7.AC3]
constrained_by: [A-WOOD-1, A-UI-1, A-DRW-1, M-STOCK-1]
design: [SCR-WOOD-08.E5, SCR-WOOD-08.E6, SCR-WOOD-08.E7, SCR-WOOD-08.S2]
requires: [R-WOOD-016, R-WOOD-004, R-DRW-001]
hash: ba699bb366ce
pins: [specification@0.21.3]
---

C1: A-WOOD-1 MUST place every sheet part, in its quantity, on as few sheets of its stock as it finds, with at least the saw's kerf between parts and no part over the edge.
C2: A-WOOD-1 MUST keep each part's grain along the sheet's grain while Keep grain direction is on, and otherwise, or for stock without grain, also turn parts by 90°.
C3: A-WOOD-1 MUST arrange parts so that every sheet can be cut with straight cuts from edge to edge of the remaining piece, and number the first three cuts.
C4: A-WOOD-1 MUST use rectangles around parts that are not rectangular.
C5: A-WOOD-1 MUST report the share of each sheet's area that its parts use, rounded to whole percent.
C6: A-WOOD-1 MUST list a part that does not fit the empty sheet, with its size, and lay out the others.
C7: A-WOOD-1 MUST return the same layout for the same input, within 5 s for 60 parts, and be cancellable.
C8: A-DRW-1 MUST print each sheet on its own page with every part's name, size and grain.
C9: A-UI-1 MUST mark the layout as out of date when a part changes, and compute it again on Optimise or when it is opened.
V1: Parts that just fit with the kerf use one sheet and those that just do not use more; grain, cuts and repeatability hold.
<!-- file: TC-1.md -->
---
id: TC-1
title: The kerf decides
verifies: [C1, C5]
---

GoogleTest.

**Given** a kerf of 1/8 in and eight square parts on 48 × 96 in sheets,
**when** they are 23 9/10 in, and then 23 19/20 in,
**then** the first need 1 sheet at 99 %, and the second 3 sheets.
<!-- file: TC-2.md -->
---
id: TC-2
title: Grain
verifies: [C2]
---

GoogleTest.

**Given** two parts of 60 × 20 with the grain along the 20 in side, in plywood and then in MDF with no direction,
**when** laid out with Keep grain direction on,
**then** the plywood parts are refused as larger than the 48 in width across the grain, and the MDF ones share a sheet.
<!-- file: TC-3.md -->
---
id: TC-3
title: Can be sawn, and repeats
verifies: [C3, C4, C7]
---

GoogleTest.

**Given** 60 parts with sizes between 4 and 30 in from a fixed seed, ten of them round,
**when** laid out twice,
**then** both layouts are equal, each was found within 5 s on the CI reference machine, every sheet can be split into its parts by cuts from edge to edge, three cuts are numbered, and no more sheets are used than 1.4 times the total area of the parts' rectangles divided by the area of a sheet, rounded up.
<!-- file: TC-4.md -->
---
id: TC-4
title: Too large, out of date, printed
verifies: [C6, C8, C9]
---

Qt Test.

**Given** the parts of a cabinet and one of 50 × 100 in,
**when** the layout is opened, printed, and a part then changed,
**then** the large one is listed in red with its size; the PDF has a page per sheet whose labels match the parts; and the layout shows that it is out of date until Optimise is clicked.
<!-- file: prose.md -->
**Requirement.** The parts are arranged on real sheets, usually 48 × 96 in, with the width of the saw's cut (1/8 in) between them. Their grain follows the sheet's grain while "Keep grain direction" is on; otherwise they may be turned. Every layout can be cut on a table saw, with cuts that go right across the piece in hand, and the first three cuts are numbered. Parts that are not rectangular count as their surrounding rectangle. Each sheet shows how much of it is used, for example "81 % used". A part too large for a sheet is listed and the rest is laid out. The result is the same every time, takes at most 5 seconds for 60 parts, and prints one page per sheet with names, sizes and grain. If a part changes, the layout is marked as out of date.

**Rationale.** The result tells members how many sheets to buy and where to cut first (SRC-23#p18). The tutorial's 81 % depends on parts whose sizes it does not give, so it is an example and not a test. Straight cuts across, the time limit and the three numbered cuts are assumed.

**Verification.** GoogleTest with exact fits; every result is checked for distance, edges, grain and cuts.
