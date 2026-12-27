---
id: F-WOOD-3
title: Joinery
status: active
version: 0.2.0
rev: 0
page: FEAT.WOOD
slot: features
order: 3
source: [SRC-15#p6, SRC-15#p19, SRC-15#p27, SRC-16#p20, SRC-26#p10]
requires: [F-WOOD-2]
hash: 4f5766ae054f
---

G1: A joint changes two parts at once, and drawing both halves separately is slow and easily leaves them mismatched.
C1: Must: dado, rabbet, mortise and tenon, dowel, pocket hole and box joints are made from one command that changes both parts (WW-3).
C2: Must: joints take their sizes from the real thickness of the parts and follow when it changes.
C3: Should: parts that a joint made longer are pointed out, also in the cut list (UF-49).
AC1: Choosing a side and a shelf and then Dado cuts the groove and lengthens the shelf to fit in one step (UC-1) (SRC-15#p11, UC-11 step 4).
AC2: A mortise and tenon with a tenon 1/4 in thick and 1 in long, applied to all four aprons, makes eight joints; each leg has two mortises (UC-1) (SRC-26#p10, step 9).
AC3: After that joint the aprons are highlighted, and their cut-list rows show "+1 in tenon" (UC-2) (SRC-26#p10, step 9; UF-49).
AC4: Changing the thickness of the stock resizes the joints, and both parts still fit (UC-1).
AC5: Each of the six joint types can be made between two parts that meet (UC-1) (WW-3).
<!-- file: prose.md -->
**Problem.** Cut a groove in one board and the other board must get longer. Doing both by hand, in two sketches, is where cabinets go wrong on screen and then in the shop.

**Change.** Select two parts that meet, choose the joint, and both change together. Dado, rabbet, mortise and tenon, dowel, pocket hole and box joint are available. Sizes start from the parts' real thickness and follow it. When a joint makes a part longer, HackCAD points at the part and adds a note to its line in the cut list, so nobody cuts the apron an inch short.
<!-- file: usecases/UC-1.md -->
---
id: UC-1
title: Join two parts
---

**Actor:** a woodworker with two parts that touch or meet. **Precondition:** both parts were cut from stock.

**Goal:** a joint that fits, without working out both halves.

**Outcome:** both parts are changed, and stay matched.
<!-- file: usecases/UC-2.md -->
---
id: UC-2
title: See what the joint did to my parts
---

**Actor:** a woodworker checking sizes. **Precondition:** a joint with a tenon or a groove was made.

**Goal:** know which parts are now longer, and by how much.

**Outcome:** lengthened parts are pointed out in the model and in the cut list.
