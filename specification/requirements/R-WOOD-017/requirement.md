---
id: R-WOOD-017
title: Board feet and lumber order
status: active
version: pending
rev: 2
page: REQ.WOOD
slot: reqs
order: 17
source: [F-WOOD-7.C2, F-WOOD-7.C3, F-WOOD-7.C4, F-WOOD-7.AC2]
constrained_by: [A-WOOD-1, A-UI-1, M-STOCK-1]
design: [SCR-WOOD-08.E4]
requires: [R-WOOD-016]
hash: e38f8c61a916
pins: [specification@0.21.3]
refs: [A-UI-1, A-WOOD-1]
---

C1: A-WOOD-1 MUST compute board feet as rough thickness × width × length in inches, divided by 144, and count rough lumber thinner than 1 in as 1 in.
C2: A-WOOD-1 MUST use for a rough board the thickness it is sold as, the part's width, and the part's length plus 1 in; for a part milled square, the rough thickness counts also as its width; for ready boards, the nominal thickness and width.
C3: A-WOOD-1 MUST add waste as a percentage: 20 % for FAS, 30 % for #1 common, or a number from 0 to 100 that the member types; FAS is the default, and one number counts for all rough lumber of the project.
C4: A-WOOD-1 MUST give each lumber stock's total rounded to the nearest whole board foot and at least 1, with the exact number on hover.
C5: A-WOOD-1 MUST order rough stock thinner than 3/4 in by the piece, each piece 1 in larger than its part on every side.
C6: A-WOOD-1 MUST order sheets by the count from the sheet layout, and ready boards by the number of lengths needed to cut the parts with the saw's kerf between them, one part to a board's width and no waste added.
C7: A-UI-1 MUST show the order beside the cut list, and the waste next to the grade's name.
C8: A-UI-1 MUST name in the order each part that is larger than its stock.
C9: A-WOOD-1 MUST order for every part in its quantity in the cut list, and A-UI-1 names the drawn parts that are not placed while others are.
V1: The coffee table's order is 12 and 6 board feet and one piece of 8 × 8 in, and other values of waste change it as computed.
