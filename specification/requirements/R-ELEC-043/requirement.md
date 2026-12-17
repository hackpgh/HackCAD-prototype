---
id: R-ELEC-043
title: Traces follow a part as it moves
status: active
version: 0.2.0
rev: 0
page: REQ.ELEC
slot: reqs
order: 43
source: [F-ELEC-4.C7, F-ELEC-4.AC6, F-ELEC-4.AC7, SRC-15#p32, SRC-21#p11, SRC-28#p14]
requires: [R-ELEC-012, R-ELEC-041]
constrained_by: [A-ELEC-2, A-REND-1, A-UI-1]
design: [SCR-ELEC-02.S5, SCR-ELEC-02.I6, SCR-ELEC-02.I7]
hash: 97dcfea2f586
pins: [specification@0.10.28]
---

C1: A-REND-1 MUST stretch the traces of a dragged part with it as straight lines in every frame, and keep a faint ghost at the part's old place until the drag ends.
C2: A-ELEC-2 MUST route again only the nets that touch the part when the pointer has rested for 100 ms, and after the drop, pushing unlocked traces of other nets aside by the rules of R-ELEC-012.
C3: A-ELEC-2 MUST return that routing within 200 ms for a board with 30 parts and 60 connections, and drop it when the pointer moves on.
C4: A-ELEC-2 MUST NOT change locked traces; a locked trace that the move breaks or brings too close is reported as a design error.
C5: A-ELEC-2 MUST draw a net it cannot route within the rules along its cheapest path as an overlap (R-ELEC-044), and not refuse the move.
C6: A-UI-1 MUST make the move and all routing that follows from it one undo step.
C7: A-ELEC-2 MUST route every net without locked traces again on Tidy routing.
V1: Dragging S1 by 10 mm re-routes D2 and GND only, and one undo restores the board exactly.
