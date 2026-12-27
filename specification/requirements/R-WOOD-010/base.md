---
id: R-WOOD-010
title: Panel from boards
status: active
version: 0.2.0
rev: 0
page: REQ.WOOD
slot: reqs
order: 10
source: [F-WOOD-4.C5, F-WOOD-4.AC4]
constrained_by: [A-EVAL-1, A-WOOD-1, A-UI-1, M-FEAT-1]
design: [SCR-WOOD-05.E1, SCR-WOOD-05.E2, SCR-WOOD-05.E3, SCR-WOOD-05.S1, SCR-WOOD-05.S2, SCR-WOOD-05.I2, SCR-WOOD-05.I1, SCR-WOOD-05.A1]
requires: [R-WOOD-003]
hash: cf0cbbf1f103
pins: [specification@0.19.16]
---

C1: A-EVAL-1 MUST split a panel's width into the smallest number of equal boards that are no wider than the given board width, and keep the panel one body for later features.
C2: A-EVAL-1 MUST run the grain along the panel's length and turn the growth rings of every second board over.
C3: A-EVAL-1 MUST let the member move a joint between two boards, and keep each board at least 1 in wide.
C4: A-WOOD-1 MUST list each board of the panel on the cut list with its own width.
C5: A-EVAL-1 MUST split each piece again by the same rule when the panel is split in two.
C6: A-UI-1 MUST show the ends of the boards with their rings, and the line "Alternating rings keep the top flatter".
V1: The coffee table top gets four boards, and its two halves are split again after the cut.
<!-- file: TC-1.md -->
---
id: TC-1
title: The coffee table top
verifies: [C1, C2, C4]
---

GoogleTest.

**Given** 44 × 22 in from walnut 4/4 milled to 3/4, with boards about 5 1/2 in,
**when** the panel is made,
**then** it is one body; the cut list has 4 boards of 44 × 5 1/2 × 3/4; the ring directions are up, down, up, down.
<!-- file: TC-2.md -->
---
id: TC-2
title: Split and drag
verifies: [C3, C5]
---

GoogleTest.

**Given** that panel,
**when** its second joint is moved 1 in, then a joint is moved to leave 1/2 in, then the panel is split 14 in from the front,
**then** widths become 5 1/2, 6 1/2, 4 1/2, 5 1/2; the second move is refused; and the pieces have 3 boards of 4.667 in and 2 boards of 4 in.
<!-- file: TC-3.md -->
---
id: TC-3
title: End-grain picture
verifies: [C6]
---

Qt Test.

**Given** the panel dialog with 22 in and 5 1/2 in,
**when** the width becomes 5,
**then** the picture goes from four boards with the line about rings to one board with "One board is wide enough".
<!-- file: prose.md -->
**Requirement.** A wide panel is glued from boards. The member gives its size, a lumber stock and about how wide the boards are; HackCAD uses as few equal boards as possible without going over that width. A 44 × 22 in top with boards about 5 1/2 in wide has four. Grain runs along the length, and every second board is turned over so that the growth rings alternate. The panel shows the board ends and says why: "Alternating rings keep the top flatter". Joints between boards can be dragged, down to 1 in per board. The panel behaves as one part, but the cut list shows every board. If the panel is later split, each piece is divided into boards again.

**Rationale.** SRC-26#p11 gives the size and the four boards; SRC-26#p12 says the joints are planned again after the split. The 1 in limit is assumed.

**Verification.** GoogleTest; Qt Test for the picture.
