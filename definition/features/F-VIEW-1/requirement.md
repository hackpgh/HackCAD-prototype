---
id: F-VIEW-1
title: 3D viewport, view cube, standard views
status: active
version: 0.2.0
rev: 0
page: FEAT.VIEW
slot: features
order: 1
source: [SRC-15#p18, SRC-15#p25, SRC-16#p5, SRC-16#p6, SRC-16#p34, SRC-20#p13]
requires: [F-APP-1]
hash: e511577f7d69
---

G1: A member can look at the part from any side, point at what they mean, and never lose track of which way is up.
C1: The model is shown in 3D and can be orbited, panned and zoomed smoothly (VW-1). Must.
C2: The view can be perspective or orthographic, and can jump to standard views (VW-1). Must.
C3: What is under the pointer is highlighted, and a click selects it; more can be added to the selection. Must.
C4: Looking from below is labelled as flipped, shows which edge is the front, and shows the top's features faintly (UF-25). Must.
AC1: The view turns to exactly front, top, right, back, bottom, left or isometric in one action (UC-1).
AC2: Pointing at a face, edge or body highlights it before the click, and the click selects the thing that was highlighted (UC-1).
AC3: Choosing the bottom view shows "Bottom (flipped on X)", a front/back marker and faint top features (SRC-20#p13, step 11) (UC-2).
AC4: Orbiting a typical part stays at 60 frames per second on the hardware floor (UC-1).
