---
id: F-VIEW-3
title: Section view
status: active
version: 0.12.1
rev: 1
page: FEAT.VIEW
slot: features
order: 3
source: [SRC-15#p18, SRC-18#p28, SRC-16#p28, SRC-20#p16]
requires: [F-VIEW-1]
hash: f49fbfafa233
pins: [definition@0.11.2]
refs: [UC-1]
---

G1: A member can look inside a part or assembly at any depth, to check walls, lips and clearances.
C1: The view can be sliced along a plane that the member picks and moves (VW-1). Must.
C2: The cut faces are filled and marked, so solid and empty are easy to tell apart. Must.
C3: A section changes only the view; the model and exports stay whole. Must.
AC1: A section through a box with a 2 mm wall shows the wall as a filled band 2 mm thick (UC-1).
AC2: While the section plane is dragged through a model of 500,000 triangles, the slice follows at 30 frames per second or more on the hardware floor (UC-1).
AC3: Closing the section brings back the whole model, and no step is added to the history (UC-1).
AC4: A section can be placed on the front, top or right plane or on a picked flat face, moved by its arrow or a typed offset, and flipped to show the other half (UC-1).
