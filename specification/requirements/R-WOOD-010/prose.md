**Requirement.** A wide panel is glued from boards. The member gives its size, a lumber stock and about how wide the boards are; HackCAD uses as few equal boards as possible without going over that width. A 44 × 22 in top with boards about 5 1/2 in wide has four. Grain runs along the length, and every second board is turned over so that the growth rings alternate. The panel shows the board ends and says why: "Alternating rings keep the top flatter". Joints between boards can be dragged, down to 1 in per board. The panel behaves as one part, but the cut list shows every board. If the panel is later split, each piece is divided into boards again.

**Rationale.** SRC-26#p11 gives the size and the four boards; SRC-26#p12 says the joints are planned again after the split. The 1 in limit is assumed.

**As built (#77).** The board width is the widest a board may get. A joint is moved with the pointer; the widths cannot be typed one by one. There is no cut list yet (#81), so C4 is met only in part: the view `glue_ups` gives every board of every panel with its width, length, thickness and rings, and the cut list must take these in place of the one body. The rule about alternating rings is common shop advice and is not a matter of strength.

**Verification.** GoogleTest; Qt Test for the picture.
