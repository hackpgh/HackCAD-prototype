---
id: R-WOOD-017
title: Board feet and lumber order
status: active
version: 0.2.0
rev: 0
page: REQ.WOOD
slot: reqs
order: 17
source: [F-WOOD-7.C2, F-WOOD-7.C3, F-WOOD-7.C4, F-WOOD-7.AC2]
constrained_by: [A-WOOD-1, A-UI-1, M-STOCK-1]
design: [SCR-WOOD-08.E4]
requires: [R-WOOD-016]
hash: a573843f19ea
pins: [specification@0.21.3]
---

C1: A-WOOD-1 MUST compute board feet as rough thickness × width × length in inches, divided by 144.
C2: A-WOOD-1 MUST use for a rough board the thickness it is sold as, the part's width, and the part's length plus 1 in; for a part milled square, the rough thickness counts also as its width; for ready boards, the nominal thickness and width.
C3: A-WOOD-1 MUST add waste as a percentage: 20 % for FAS, 30 % for #1 common, or a number from 0 to 100 that the member types; FAS is the default.
C4: A-WOOD-1 MUST give each lumber stock's total rounded to the nearest whole board foot and at least 1, with the exact number on hover.
C5: A-WOOD-1 MUST order rough stock thinner than 3/4 in by the piece, each piece 1 in larger than its part on every side.
C6: A-WOOD-1 MUST order sheets by the count from the sheet layout, and ready boards by the number of lengths needed to cut the parts with the saw's kerf between them.
C7: A-UI-1 MUST show the order beside the cut list, and the waste next to the grade's name.
V1: The coffee table's order is 12 and 6 board feet and one piece of 8 × 8 in, and other values of waste change it as computed.
<!-- file: TC-1.md -->
---
id: TC-1
title: The coffee table's order
verifies: [C1, C2, C3, C4, C5]
---

GoogleTest.

**Given** walnut 4/4 boards totalling 22 in of width and 44 in long, aprons 4 in wide, two 39 1/2 and two 17 1/2 in long; four maple 12/4 blanks 2 1/4 in square and 18 1/4 in long; a maple 1/8 in insert of 6 × 6; grade FAS,
**when** the order is made,
**then** walnut is 10.153 bd ft net and reads 12, maple 12/4 is 4.8125 net and reads 6, and maple 1/8 in reads 1 piece 8 × 8 in.
<!-- file: TC-2.md -->
---
id: TC-2
title: Grade and own waste
verifies: [C3]
---

GoogleTest.

**Given** the same table,
**when** the grade is #1 common, then 0 % is typed, then 120 %,
**then** walnut reads 13, then 10, and 120 % is refused.
<!-- file: TC-3.md -->
---
id: TC-3
title: 2×4s and sheets
verifies: [C2, C6]
---

GoogleTest.

**Given** five parts of 2×4, each 31 in long, with a kerf of 1/8 in, and parts that fill two sheets,
**when** the order is made,
**then** it reads 2 lengths of 2×4 × 96 in (three parts need 93 1/4 in of the first) and 2 sheets; the board feet of one 96 in 2×4 are 5.33.
<!-- file: TC-4.md -->
---
id: TC-4
title: Shown with the grade
verifies: [C7]
---

Qt Test.

**Given** the Lumber order tab,
**when** it opens,
**then** the waste reads "FAS · 20 %", and hovering Walnut 4/4 shows 12.18.
<!-- file: prose.md -->
**Requirement.** Rough lumber is sold by the board foot: thickness × width × length in inches, divided by 144. The order takes the thickness as sold (4/4 is 1 in), the part's width, and its length plus 1 in for milling. Square blanks are counted as wide as the rough board is thick. Waste is then added by grade: 20 % for FAS, 30 % for #1 common, or any number the member prefers. The total is rounded to the nearest board foot, at least 1. Wood thinner than 3/4 in is bought by the piece, 1 in larger on every side. Plywood is bought by the sheet, as the sheet layout counts them, and ready boards such as 2×4s by the number of 8 ft lengths.

**Rationale.** With these rules the coffee table of SRC-26#p17 comes out as the tutorial says: walnut 10.15 bd ft, with 20 % waste 12.18, so 12; maple 4.81, with waste 5.78, so 6; and one piece of 8 × 8 in for the 6 in inlay. FAS at 20 % is from the source; 30 % for #1 common, the rounding and the by-the-piece limit are assumed.

**Verification.** GoogleTest on the coffee table and on ready boards.
