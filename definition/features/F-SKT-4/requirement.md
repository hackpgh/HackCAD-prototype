---
id: F-SKT-4
title: Degrees of freedom shown
status: active
version: 0.2.0
rev: 0
page: FEAT.SKT
slot: features
order: 4
source: [SRC-15#p15, SRC-15#p39, SRC-18#p6, SRC-18#p7, SRC-20#p7]
requires: [F-SKT-3]
hash: af251753b82f
pins: [definition@0.12.1]
---

G1: A member can see what in a sketch can still move and knows what to add to stop it.
C1: Must: show the directions in which selected free geometry can still move (SK-6).
C2: Must: name what is missing in words, with a count (SK-6).
C3: Must: pin a sketch to the origin or to projected geometry in one step (SK-6).
C4: Must: allow a partly free sketch to be used for features.
AC1: Selecting a rectangle with no position shows arrows in four directions; one with only its width fixed shows an up-down arrow on its top edge (UC-1).
AC2: A rectangle with a width but no height or position reports "2 things free: height, position" (UC-1).
AC3: A fully dimensioned rectangle that floats becomes fully defined after one Lock position action (UC-1).
AC4: A partly free sketch can be extruded without a warning dialog (UC-1).
N1: The reminder on a partly free sketch's history step belongs to F-HIST-1.
