---
id: F-MOT-3
title: Linkages and mechanism mirroring
status: active
version: 0.2.0
rev: 0
page: FEAT.MOT
slot: features
order: 3
source: [SRC-15#p20, SRC-15#p21, SRC-15#p22, SRC-15#p29, SRC-18#p31, SRC-24#p14, SRC-24#p15, SRC-24#p17]
requires: [F-MOT-2, F-SKT-2]
hash: f74a5431e0f1
pins: [definition@0.10.1]
---

G1: A member can design a linkage by its motion and turn it into parts.
C1: A linkage is sketched as bars and pivots, with its type and swing angle named as lengths are typed (TU-6, Should; UF-73, Must if linkages ship).
C2: Lengths can be suggested for a target swing angle (UF-73, Must if linkages ship).
C3: A linkage sketch becomes printable bars with pin holes on separate layers (TU-6, Should).
C4: One action mirrors a mechanism's bodies, joints and drive, with a shared input by default (UF-74, Must if linkages ship).
C5: Cams, bevel gears and worm gears can be generated (MX-6, Should).
AC1: Lengths 6, 30, 18 and 28 mm are named Crank-rocker, crank turns fully, rocker swings 43° (SRC-24#p14, step 13) (UC-1).
AC2: Lengths that cannot close or whose crank cannot turn are said to be so while they are typed (UC-1).
AC3: Asking for a 51° swing proposes a 15 mm rocker for the same crank, coupler and ground (UC-1).
AC4: Making links with thickness 3, width 6 and 2 mm pins gives three bodies on separate layers with holes at the pivots (SRC-24#p15, step 14) (UC-2).
AC5: Mirroring the wing mechanism gives two wings on one motor, and a change to the first appears in the second (SRC-24#p17, step 16) (UC-3).
AC6: A cam, a bevel pair and a worm pair each turn with their driven part at the stated motion or ratio (UC-4).
N1: Linkages and Make links are the fifth item to be cut if time runs short; the toaster would then use a library crank kit (SRC-29#p9).
