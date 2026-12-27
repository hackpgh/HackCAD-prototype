---
id: F-WOOD-8
title: Test fit and exploded build order
status: active
version: 0.12.3
rev: 1
page: FEAT.WOOD
slot: features
order: 8
source: [SRC-15#p6, SRC-15#p11, SRC-15#p19, SRC-16#p20, SRC-26#p14]
requires: [F-WOOD-3]
hash: d811574c0357
refs: [F-ASM-3, F-FAB-1, F-MOT-2, UC-1, UC-11, UC-2]
---

G1: A gap or a clash found in the shop costs a sheet of plywood; on screen it costs nothing.
C1: Must: the parts are checked for gaps in their joints and for overlaps, with sizes (WW-4).
C2: Must: the build order can be stepped through in an exploded view (WW-4).
AC1: A bookshelf with a shelf 1/16 in too short reports that gap at that joint, and repairing it clears the report; any distance above 0.010 in beyond the joint's fit gap, up to 2 in, between faces that a joint brings together counts as a gap (UC-1) (SRC-16#p20, UC-11 branch).
AC2: Two parts that share more than 0.001 in of the same space are reported with both names and the size of the overlap, the largest place first (UC-1) (SRC-15#p11, UC-11 step 5).
AC3: A joint as designed, dry and without gaps, gives no report (UC-1).
AC4: The exploded view shows the parts coming together one step at a time, 1 s per step when played, in an order the member can change; a part that can no longer go in is warned about, and the model is left unchanged (UC-2) (SRC-15#p11, UC-11 step 5).
N1: The test fit reports overlaps with bought and reference bodies too (F-FAB-1). The clearance report of an assembly and the check of moving parts belong to F-ASM-3 and F-MOT-2.
