---
id: R-ELEC-040
title: Automatic placement
status: active
version: 0.2.0
rev: 0
page: REQ.ELEC
slot: reqs
order: 40
source: [F-ELEC-4.C4, F-ELEC-4.C5, F-ELEC-4.AC4, F-ELEC-4.AC5, SRC-15#p32, SRC-28#p13, SRC-28#p19]
requires: [R-ELEC-017, R-ELEC-019]
constrained_by: [A-ELEC-2, A-SOLV-1, A-UI-1]
design: [SCR-ELEC-02.E10, SCR-ELEC-05.E4, SCR-ELEC-05.E5, SCR-ELEC-05.E9, SCR-ELEC-05.S1, SCR-ELEC-05.S4, SCR-ELEC-05.S5, SCR-ELEC-05.S6, SCR-ELEC-05.I1]
hash: 9a4c10a8f3b6
pins: [specification@0.10.28]
---

C1: A-ELEC-2 MUST start placement from the current positions, which after a promotion are those of the breadboard arrangement, and use the method and weights recorded by R-ELEC-019.
C2: A-ELEC-2 MUST move only free parts, and partly placed parts only along the directions that their constraints leave free.
C3: A-ELEC-2 MUST NOT move a part that is fully placed or locked.
C4: A-ELEC-2 MUST place connectors and switches along the edges and the controller nearest the centre, capacitors marked as decoupling within 5 mm of their supply pin, and turn parts in steps of 90°, as far as C2 allows.
C5: A-ELEC-2 MUST return a placement in which no parts overlap and every part outline is at least 2 mm inside the board, or report which parts do not fit and change nothing.
C6: A-ELEC-2 MUST return the same placement for the same board and seed, and use the next seed for each Try again.
C7: A-ELEC-2 MUST search on Smaller board for a smaller outline in steps of 1 mm on each side, down to the smallest that still routes at least as many connections, and change nothing when there is none.
C8: A-ELEC-2 MUST place a board of up to 30 parts within 2 s, and stop within 100 ms when cancelled with the board unchanged.
C9: A-UI-1 MUST run it on promotion and on Auto layout ▸ Selected parts or Whole board, where Selected parts treats all other parts as locked, and add placement and routing together as one undo step.
V1: A locked part is at exactly the same position after ten runs with ten seeds, and no placement has overlapping parts.
