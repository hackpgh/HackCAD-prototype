---
id: F-DRW-4
title: GD&T basics and general tolerance block
status: active
version: 0.2.0
rev: 0
page: FEAT.DRW
slot: features
order: 4
source: [SRC-15#p8, SRC-15#p20, SRC-22#p8, SRC-22#p19]
requires: [F-DRW-1, F-MACH-2, F-MACH-4]
hash: b799ded8c1db
pins: [definition@0.11.2]
---

G1: A machinist must know how exact each feature has to be, and which faces to machine, without asking.
C1: Must: the sheet states the general tolerance that applies where nothing else is given.
C2: Should: faces can be labelled as datums, and basic geometric tolerances can refer to them (MC-4).
C3: Should: faces marked as machined show their finish symbol on the sheet.
AC1: A sheet from the Machining type has a general tolerance block filled in, and changing it changes the block (UC-1) (SRC-15#p8).
AC2: A bore can be given a position tolerance that refers to datums A and B; its frame shows the symbol, the value and the letters (UC-1) (MC-4).
AC3: The machined faces of the side plate carry the symbol for Ra 3.2 on the sheet (UC-1) (SRC-22#p19, step 17).
AC4: A geometric tolerance that refers to a datum that no longer exists is shown for review (UC-1).
N1: "Basic" GD&T is six characteristics: flatness, circularity, perpendicularity, parallelism, position and runout. The sources do not list them; the choice is assumed.
