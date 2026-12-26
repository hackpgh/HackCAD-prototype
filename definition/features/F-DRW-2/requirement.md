---
id: F-DRW-2
title: Section views and model dimensions on sheets
status: active
version: 0.2.0
rev: 0
page: FEAT.DRW
slot: features
order: 2
source: [SRC-15#p11, SRC-15#p18, SRC-15#p26, SRC-20#p16, SRC-20#p17, SRC-22#p19]
requires: [F-DRW-1]
hash: a407cc99e2d8
pins: [definition@0.12.1]
---

G1: Outside views hide depths, and typing dimensions again that were already given while modelling wastes time and invites mistakes.
C1: Must: a sheet can have a section view along a line across another view (VW-2).
C2: Must: a sheet can have an enlarged detail of part of a view (VW-2).
C3: Must: the dimensions typed while modelling are brought onto the sheet in one action (VW-2).
C4: Could: the app suggests a section when a part has depths that no view shows (UF-36).
AC1: A section through the bit opening of the router table top shows the slot depth and the recess at once, labelled Section A-A (UC-1) (SRC-20#p16, step 14).
AC2: Importing the model dimensions of the router table top places six dimensions and callouts with no overlaps (UC-2) (SRC-20#p17, step 15).
AC3: The cast side plate gets front and top views and a section through its bearing bore, machined features dimensioned first (UC-2) (SRC-22#p19, step 17).
AC4: A part with a blind pocket and no section gets a suggestion to add one; a plain plate does not (UC-1) (UF-36).
