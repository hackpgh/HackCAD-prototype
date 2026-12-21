---
id: R-LIB-013
title: Show the cut while dragging and the mode in the tree
status: active
version: 0.2.0
rev: 0
page: REQ.LIB
slot: reqs
order: 13
requires: [R-LIB-006]
source: [F-LIB-2.C4]
constrained_by: [A-UI-1, A-REND-1, A-EVAL-1]
design: [SCR-LIB-02.E5, SCR-LIB-02.E8, UXR-LIB-002.C1]
hash: c33f75dc69ef
pins: [specification@0.19.16]
---

C1: A-REND-1 MUST draw the volume that the footprint will remove as a red-tinted see-through ghost in the host while the part is dragged as a Footprint.
C2: A-UI-1 MUST renew the ghost within 100 ms after each movement, and leave the document unchanged until the drop is accepted.
C3: A-UI-1 MUST show a chip with Footprint, Part or Reference on the tree row of every inserted part.
C4: A-UI-1 MUST change the mode from the chip's menu, with the effect on parts list and exports in each entry.
V1: A motor is dragged across a plate and cancelled.
