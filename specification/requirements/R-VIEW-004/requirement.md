---
id: R-VIEW-004
title: Labelled bottom view
status: active
version: 0.10.12
rev: 1
page: REQ.VIEW
slot: reqs
order: 4
source: [F-VIEW-1.AC3, F-VIEW-1.C4, SRC-15#p25, SRC-20#p13, SRC-16#p31]
constrained_by: [A-REND-1, A-UI-1]
design: [SCR-SHELL-06.E4, SCR-SHELL-06.E5, SCR-SHELL-06.S1]
requires: [R-VIEW-002]
hash: 1d0af8c1831d
pins: [specification@0.10.15]
refs: [A-REND-1, A-UI-1]
---

C1: A-UI-1 MUST show the label "Bottom (flipped on X)" while the view looks along the model's up direction from below, within 1°, upright and with the front at the upper side, also within 1°.
C2: A-REND-1 MUST turn the bottom view as a flip about the X axis, so that left and right stay the same as in the top view and front and back change places.
C3: A-UI-1 MUST show "FRONT" and "BACK" at the matching edges of the model in that view; when such an edge is out of sight, as near to it as the view has room.
C4: A-REND-1 MUST draw the outlines of features on the top side as faint ghosts in dotted lines, and hidden pockets as dashed lines, in that view. They come from the model that is shown: while those of a changed model are not found yet, there are none.
C5: A-UI-1 MUST let a sketch in that view snap to the ghosted outlines' centres and points only through projected geometry.
C6: A-UI-1 MUST remove the label, marker and ghosts as soon as the view leaves the bottom.
V1: A hole near the left front corner of the part is at the upper left of the screen in the bottom view.
