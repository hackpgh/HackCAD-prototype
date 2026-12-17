---
id: R-VIEW-009
title: Appearance materials
status: active
version: 0.2.0
rev: 0
page: REQ.VIEW
slot: reqs
order: 9
source: [F-VIEW-6.AC1, F-VIEW-6.AC2, F-VIEW-6.AC4, F-VIEW-6.C1, F-VIEW-6.C2, SRC-15#p14, SRC-15#p21, SRC-26#p16, SRC-24#p19]
constrained_by: [A-REND-1, M-BODY-1]
design: [SCR-SHELL-09, UC-SHELL-07]
requires: [R-VIEW-007]
hash: 31b8b1e32ae5
pins: [specification@0.10.15]
---

C1: A-REND-1 MUST ship at least these appearances: walnut, maple, oak, cherry, pine, birch plywood and MDF; aluminium, steel and brass; translucent white PETG and translucent clear; and a glowing appearance with colour and brightness.
C2: A-REND-1 MUST run the wood grain along the part's recorded grain direction, at true scale, with end grain on faces across it.
C3: A-REND-1 MUST draw translucent bodies so that bodies and glowing parts behind them show through, dimmed and tinted.
C4: A-REND-1 MUST light neighbouring translucent bodies from a glowing body.
C5: A-REND-1 MUST include all textures in the app and draw "Realistic" at 30 frames per second or more for 500,000 triangles on the hardware floor.
C6: A-DOC-1 MUST store an appearance on the body, change it as one undoable command, and change neither geometry nor exports with it.
V1: Turning the grain arrow by 90° turns the pattern by 90°.
