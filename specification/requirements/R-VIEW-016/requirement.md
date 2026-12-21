---
id: R-VIEW-016
title: A grid on the ground plane shows the size of things
status: active
version: 0.14.6
rev: 1
page: REQ.VIEW
slot: reqs
order: 16
source: [F-VIEW-1.C10, F-VIEW-1.AC15, F-VIEW-1.AC4, SRC-38]
constrained_by: [A-REND-1, A-UI-1]
requires: [R-VIEW-001, R-VIEW-002]
design: [SCR-SHELL-06.E12, SCR-SHELL-06.E13, SCR-SHELL-06.S2, SCR-SHELL-06.S7, SCR-SHELL-06.I15, SCR-SHELL-04.E2]
hash: 1538b7014e50
refs: [A-REND-1, A-UI-1, F-VIEW-1, R-SKT-015]
pins: [specification@0.20.9]
---

C1: A-REND-1 MUST draw, in the 3D view while no sketch is open, a grid on the Top plane (z = 0) whose lines pass through the origin, depth-tested so that bodies hide it, 1 px wide in the theme's grid colour.
C2: A-REND-1 MUST draw the grid's line along the X axis in the axis red and its line along the Y axis in the axis green, each at 50 % opacity, fading with the rest of the grid over its outer quarter.
C3: A-REND-1 MUST space the grid's lines by the smallest step of the project's units (millimetres, decimal inches or inch fractions) that keeps them at least 20 px apart at the point where the view's centre meets the Top plane, as the sketch grid of R-SKT-015 C3 does, and choose it again when the camera moves.
C4: A-REND-1 MUST draw the grid over a square of at least 1.5 times the view's diagonal about the grid crossing nearest that point, rounded up to whole steps, fading from full strength to nearly nothing in four bands over its outer quarter.
C5: A-REND-1 MUST fade the grid out as the view direction comes within 10° of the Top plane, and draw none within 3°.
C6: A-UI-1 MUST show in the status bar's units, while the grid is drawn, its step in the project's units, such as "in · 1/32 · grid 1 in" or "mm · 0.01 · grid 10 mm".
C7: A-UI-1 MUST offer View ▸ Show grid, checked at first, which turns the grid off and on at once.
C8: A-UI-1 MUST store the choice of C7 per member, not in the project, so that it holds in every project they open.
C9: A-REND-1 MUST keep orbiting at 60 frames per second on the hardware floor with the grid drawn, as F-VIEW-1.AC4 asks without it.
V1: The grid is read from the view's layers for its plane, colours, step and extent at several zooms in each unit system; the status bar text is compared; the menu choice is read back after a restart.
