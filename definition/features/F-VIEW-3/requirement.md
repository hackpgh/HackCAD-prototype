---
id: F-VIEW-3
title: Section view
status: active
version: 0.2.0
rev: 0
page: FEAT.VIEW
slot: features
order: 3
source: [SRC-15#p18, SRC-18#p28, SRC-16#p28, SRC-20#p16]
requires: [F-VIEW-1]
hash: dde6b65c24db
pins: [definition@0.11.2]
---

G1: A member can look inside a part or assembly at any depth, to check walls, lips and clearances.
C1: The view can be sliced along a plane that the member picks and moves (VW-1). Must.
C2: The cut faces are filled and marked, so solid and empty are easy to tell apart. Must.
C3: A section changes only the view; the model and exports stay whole. Must.
AC1: A section through a box with a 2 mm wall shows the wall as a filled band 2 mm thick (UC-1).
AC2: Moving the section plane updates the view while it is being dragged (UC-1).
AC3: Closing the section brings back the whole model, and no step is added to the history (UC-1).
