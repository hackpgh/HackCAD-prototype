---
id: R-ELEC-022
title: Make a copy of a linked board
status: active
version: pending
rev: 1
page: REQ.ELEC
slot: reqs
order: 22
source: [F-ELEC-1.C5, F-ELEC-1.AC6, SRC-19#p5]
requires: [R-ELEC-020, R-ELEC-010]
constrained_by: [A-ELEC-1, A-XCH-1, A-UI-1]
design: [SCR-ELEC-04.E4, SCR-ELEC-04.S5, SCR-ELEC-04.I3]
hash: b9323e1374ca
pins: [specification@0.21.4]
refs: [A-ELEC-1, A-UI-1]
---

C1: A-ELEC-1 MUST create from a linked `.kicad_pcb` board with one or two copper layers an editable board with its outline, holes, parts, nets, traces and vias, as one undoable command.
C2: A-ELEC-1 MUST keep the linked board, and leave the copy unchanged when the KiCad file changes later.
C3: A-ELEC-1 MUST refuse a copy of a board with more than two copper layers with `too_many_layers` and the number found.
C4: A-ELEC-1 MUST create from a board linked as STEP a copy with outline, holes and component positions, and without nets or traces.
C5: A-UI-1 MUST ask for confirmation, saying that the copy no longer follows KiCad, and select the copy afterwards.
V1: A part of the copy can be moved, and a later save in KiCad changes only the linked board.
