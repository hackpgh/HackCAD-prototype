---
id: F-FEAT-3
title: Fillet and chamfer edge groups
status: active
version: 0.11.2
rev: 1
page: FEAT.FEAT
slot: features
order: 3
requires: [F-FEAT-2, F-HIST-2]
source: [SRC-15#p16, SRC-15#p40, SRC-15#p61, SRC-16#p11, SRC-18#p24, SRC-18#p33, SRC-19#p14, SRC-22#p8, SRC-24#p6, SRC-25#p10]
hash: ed07f839d6ad
pins: [definition@0.4.4]
refs: [UC-1, UC-2]
---

G1: A member rounds or bevels many edges in one step, with a few named sizes, and gets clean corners.
C1: One fillet or chamfer step holds edges in lettered groups, each with its own value; a group can be set the same as another group or to a parameter (Must, FT-5).
C2: Edges that meet smoothly are picked together, and this can be switched off to pick one edge (Must, FT-2).
C3: All inside corners of a body can be picked at once.
C4: A chamfer is set by one equal distance, by two distances, or by a distance and an angle, and can be flipped (Must, FT-5).
C5: Where rounds of different sizes meet, the member can choose a smooth blend instead of a pinched corner.
C6: When a fillet cannot be built, HackCAD suggests a size that works, or a chamfer.
AC1: Rounding the case with 6 mm on the top loop and 4 mm on the bottom loop is one step with two groups, and each value stays editable (UC-1) (SRC-19#p14, step 11).
AC2: Picking inside corners on the ribbed plate selects every rib root as group A at 3 mm; the rib tops are group B at 1.5 mm (UC-1) (SRC-22#p8, step 6).
AC3: A 12 mm round over the 8 mm corners of the toaster with a smooth blend gives four corner patches where the surface turns by no more than 1° across each join with the rounds (UC-1) (SRC-24#p6, step 5).
AC4: A chamfer of 11 mm at 45° under the label tab gives an underside that slopes at 45° (UC-2) (SRC-25#p10, step 9).
AC5: Setting group B the same as group A makes B follow every later change of A (UC-1).
AC6: A radius that is too large names the edge and offers the largest size that works (UC-1) (SRC-16#p11).
