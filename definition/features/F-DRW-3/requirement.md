---
id: F-DRW-3
title: Hole tables and thread callouts
status: active
version: 0.12.1
rev: 1
page: FEAT.DRW
slot: features
order: 3
source: [SRC-15#p8, SRC-15#p20, SRC-16#p24, SRC-22#p19]
requires: [F-DRW-1, F-FEAT-5]
hash: a2275c6a1b22
pins: [definition@0.11.2]
refs: [UC-1, UC-15]
---

G1: A plate with twenty holes is unreadable with twenty dimensions, and a hand-written hole list is easily wrong.
C1: Must: a sheet can list all holes of a view with their position, size and depth (MC-3).
C2: Must: holes are tagged so a reader finds each row on the part.
C3: Must: holes and threads are called out in the usual shop notation, taken from the hole itself (MC-3).
AC1: A plate with four tapped M5 holes and two counterbored holes gets a table with six rows, and each row's tag is beside its hole (UC-1) (SRC-16#p24, UC-15 frame 4).
AC2: Moving a hole or changing its thread in the model changes its row and its callout (UC-1).
AC3: The callout of a tapped hole names its thread and depth without the member typing them (UC-1) (SRC-22#p8, step 6; SRC-22#p19, step 17).
AC4: The positions in a hole table count from the lower left corner of the part, or from another corner or round edge that is picked; a hole keeps its tag while its size stays, and a tag is never given twice (UC-1).
