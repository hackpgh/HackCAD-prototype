---
id: R-VIEW-007
title: Display modes
status: active
version: 0.9.0
rev: 1
page: REQ.VIEW
slot: reqs
order: 7
source: [F-VIEW-2.AC1, F-VIEW-2.AC2, F-VIEW-2.AC3, F-VIEW-2.C1, F-VIEW-2.C2, SRC-15#p18]
constrained_by: [A-REND-1, A-UI-1]
design: [SCR-SHELL-06.E3, SCR-SHELL-06.I6]
requires: [R-VIEW-003]
hash: 3fbe86496688
pins: [specification@0.10.15]
refs: [A-REND-1, A-UI-1]
---

C1: A-REND-1 MUST offer the modes shaded, shaded with edges, wireframe and x-ray, with shaded with edges as the default.
C2: A-REND-1 MUST draw in x-ray all faces at 30 % opacity with all edges visible, and in wireframe all edges and no faces.
C3: A-UI-1 MUST let items behind others be highlighted and selected in x-ray and wireframe, and cycle through items under the pointer with repeated clicks.
C4: A-UI-1 MUST show the current mode in the picture and the tooltip of its button and checked in its menu, and keep the mode per workspace while the project is open.
C5: A-UI-1 MUST NOT change the document, the selection or an export when the mode changes.
V1: A bearing in a closed housing can be picked in x-ray and not in shaded mode.
