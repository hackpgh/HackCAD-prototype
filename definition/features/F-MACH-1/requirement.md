---
id: F-MACH-1
title: Metal stock library
status: active
version: 0.12.4
rev: 1
page: FEAT.MACH
slot: features
order: 1
source: [SRC-15#p8, SRC-15#p20, SRC-15#p50, SRC-16#p24]
requires: [F-WOOD-1]
hash: 24a4c2f0abed
pins: [definition@0.12.3]
refs: [UC-1, UC-15]
---

G1: Metal comes in fixed sizes, and a bracket drawn to a size nobody sells costs hours of extra machining.
C1: Must: the app has a library of metal stock in inch and metric sizes: flat bar, plate, round, square, tube and angle (MC-1).
C2: Must: a part made from a metal stock remembers its size and its alloy, for drawings and for cutting speeds later (MC-1).
AC1: A member finds flat bar 1/4 × 2 in and 6 × 50 mm, and starts a bracket from either (UC-1) (SRC-15#p8).
AC2: The part's alloy and stock size appear in its drawing without being typed again (UC-1) (SRC-16#p24, UC-15 step 1).
AC3: Each of the six shapes can be used in both unit systems (UC-1) (MC-1).
AC4: Each shape has at least five inch and five metric sizes, and each size is offered in the alloys that its source sells (UC-1).
