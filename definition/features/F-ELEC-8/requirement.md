---
id: F-ELEC-8
title: Printable build sheet
status: active
version: 0.2.0
rev: 0
page: FEAT.ELEC
slot: features
order: 8
source: [SRC-15#p31, SRC-21#p13, SRC-21#p16, SRC-28#p11]
requires: [F-ELEC-3, F-ELEC-4, F-DRW-1, F-XCH-4]
hash: 250db240dfdb
pins: [definition@0.11.2]
---

G1: A member at the soldering bench wants a paper that shows what to fit, where and in what order, and that does not mislead them when the board is turned over.
C1: Should: a board prints at true size, seen from the top and, mirrored, from the underside (UF-95).
C2: Should: the sheet lists the jumpers with their lengths, the strip cuts, the drill sizes, the parts to buy and the assembly order (UF-95).
AC1: The printed board measures the same as the real one to within 0.2 mm over 70 mm (UC-1) (SRC-21#p13, step 11).
AC2: The underside view is the top view mirrored left to right, as it is seen while soldering (UC-1) (SRC-21#p13, step 11).
AC3: The night light's order is J1, U1, R1, R2, D1, S1, LDR1 (UC-1) (SRC-21#p13, step 11).
AC4: The night light's sheet lists 12 holes of 0.9 mm, 30 holes of 1.0 mm, the length of J1 and the parts to buy (UC-1) (SRC-21#p13, step 11; SRC-21#p16).
AC5: A stripboard's sheet lists each strip cut by its hole (UC-1) (SRC-28#p11).
N1: The 0.2 mm tolerance is assumed; the source only asks for 1:1.
