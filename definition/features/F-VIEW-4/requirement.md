---
id: F-VIEW-4
title: See-through occluders
status: active
version: 0.12.4
rev: 1
page: FEAT.VIEW
slot: features
order: 4
source: [SRC-15#p30, SRC-16#p6, SRC-16#p9, SRC-18#p37, SRC-26#p14]
requires: [F-VIEW-2, F-VIEW-5]
hash: 41e4e482589d
pins: [definition@0.12.1]
refs: [UC-1]
---

G1: A selected or moving part stays visible even when other parts are in front of it.
C1: Parts in front of the selection are drawn faded with dashed edges, while the selection stays solid (UF-80). Should.
C2: This works when modelling, assembling and testing motion, and ends when the selection is cleared (UF-80). Should.
C3: The member can see that parts have been faded (UF-80). Should.
AC1: With the lift panel selected, the front apron turns see-through and the mechanism behind it is visible (SRC-26#p14, step 13) (UC-1).
AC2: Clearing the selection returns every part to normal (UC-1).
AC3: Only parts between the viewer and the selection are faded, and this follows the view as it turns (UC-1).
AC4: While parts are faded the status block reads "Parts in front are see-through: N" with their number and names (UC-1).
AC5: A click on a faded part selects the selected part when that lies behind it, and otherwise the faded part (UC-1).
AC6: The faded parts follow a turn of the view or a moving part within 100 ms and do not flicker (UC-1).
