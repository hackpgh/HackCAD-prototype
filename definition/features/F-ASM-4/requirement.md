---
id: F-ASM-4
title: Part positioning constraints
status: active
version: 0.2.0
rev: 0
page: FEAT.ASM
slot: features
order: 4
source: [SRC-15#p32, SRC-15#p46, SRC-15#p48, SRC-16#p8, SRC-18#p37, SRC-28#p19]
requires: [F-ASM-1, F-SKT-3]
hash: f3390663b96c
pins: [definition@0.12.1]
---

G1: A member can position whole parts with the same plain words used in sketches, and can see which parts are still free.
C1: Parts can be centred on, concentric with, at a distance from, aligned with, equally spaced, symmetric, at an angle to, or locked (UF-105, Must).
C2: Every part is Placed, Partly placed or Free, and the state is always visible and counted (UF-105, Must).
C3: A contradiction is explained in the same words as in a sketch, and nothing moves (SRC-28#p19, Must).
AC1: Centring the display on the case's screen opening keeps it centred after the opening moves (SRC-28#p19) (UC-1).
AC2: Four buttons given equal spacing follow one spacing value (SRC-28#p19) (UC-1).
AC3: A layout with six placed and two free parts reads "6 placed · 2 free", and the free parts are told apart without relying on colour (SRC-28#p19) (UC-2).
AC4: A partly placed part can be dragged only in the directions it is still free to move (UC-2).
AC5: Adding a distance that contradicts an existing one is refused with both named, and no part moves (UC-1).
