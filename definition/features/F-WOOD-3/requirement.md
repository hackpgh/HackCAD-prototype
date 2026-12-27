---
id: F-WOOD-3
title: Joinery
status: active
version: 0.12.3
rev: 1
page: FEAT.WOOD
slot: features
order: 3
source: [SRC-15#p6, SRC-15#p19, SRC-15#p27, SRC-16#p20, SRC-26#p10]
requires: [F-WOOD-2]
hash: a23fc17173da
refs: [UC-1, UC-11, UC-2]
---

G1: A joint changes two parts at once, and drawing both halves separately is slow and easily leaves them mismatched.
C1: Must: dado, rabbet, mortise and tenon, dowel, pocket hole and box joints are made from one command that changes both parts (WW-3).
C2: Must: joints take their sizes from the real thickness of the parts and follow when it changes.
C3: Should: parts that a joint made longer are pointed out, also in the cut list (UF-49).
AC1: Choosing a side and a shelf and then Dado cuts the groove, 1/4 in deep unless another depth is set or the side is too thin for it, and lengthens the shelf by that depth in one undoable step (UC-1) (SRC-15#p11, UC-11 step 4).
AC2: A mortise and tenon with a tenon 1/4 in thick and 1 in long, applied to all four aprons, makes eight joints; each leg has two mortises (UC-1) (SRC-26#p10, step 9).
AC3: After that joint the aprons are highlighted, and their cut-list rows show "+1 in tenon" (UC-2) (SRC-26#p10, step 9; UF-49).
AC4: Changing the thickness of the stock resizes the joints, and the two parts of each still touch without overlapping (UC-1).
AC5: Each of the six joint types can be made between two parts that meet within 1/64 in; a joint that would leave less than 1/16 in of wood, or less than 1/8 in beside a tenon or a hole, and a second joint between the same two parts, are refused with the reason (UC-1) (WW-3).
