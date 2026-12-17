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
pins: [specification@0.10.28]
---

C1: A-WOOD-1 MUST compute board feet as rough thickness × width × length in inches, divided by 144.
C2: A-WOOD-1 MUST use for a rough board the thickness it is sold as, the part's width, and the part's length plus 1 in; for a part milled square, the rough thickness counts also as its width; for ready boards, the nominal thickness and width.
C3: A-WOOD-1 MUST add waste as a percentage: 20 % for FAS, 30 % for #1 common, or a number from 0 to 100 that the member types; FAS is the default.
C4: A-WOOD-1 MUST give each lumber stock's total rounded to the nearest whole board foot and at least 1, with the exact number on hover.
C5: A-WOOD-1 MUST order rough stock thinner than 3/4 in by the piece, each piece 1 in larger than its part on every side.
C6: A-WOOD-1 MUST order sheets by the count from the sheet layout, and ready boards by the number of lengths needed to cut the parts with the saw's kerf between them.
C7: A-UI-1 MUST show the order beside the cut list, and the waste next to the grade's name.
V1: The coffee table's order is 12 and 6 board feet and one piece of 8 × 8 in, and other values of waste change it as computed.
