---
id: F-VIEW-2
title: Display modes
status: active
version: 0.12.4
rev: 1
page: FEAT.VIEW
slot: features
order: 2
source: [SRC-15#p18]
requires: [F-VIEW-1]
hash: b51b024265f2
pins: [definition@0.11.2]
refs: [UC-1]
---

G1: A member can choose how solid the model looks, depending on what they need to see.
C1: The model can be shown shaded, shaded with edges, as a wireframe or as an x-ray (VW-3). Must.
C2: Changing the display never changes the model, the selection or any export. Must.
AC1: In x-ray, a bearing inside a closed housing is visible and can be selected (UC-1).
AC2: Each of the four modes can be reached in two actions, and the current mode is shown (UC-1).
AC3: An export made in any mode is identical to one made in another (UC-1).
AC4: A project opens shaded with edges; each workspace keeps its own mode while the project is open, the mode is not saved with the project, and the current mode is checked in the View menu (UC-1).
AC5: In x-ray and wireframe, repeated clicks at the same place select one item further back each time, from the front to the back and round again (UC-1).
