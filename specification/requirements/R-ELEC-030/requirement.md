---
id: R-ELEC-030
title: Handheld sample project
status: active
version: 0.2.0
rev: 0
page: REQ.ELEC
slot: reqs
order: 30
source: [F-ELEC-5.C7, F-ELEC-5.AC10, SRC-15#p28, SRC-19#p27]
requires: [R-ELEC-013, R-ELEC-027, R-ELEC-028, R-ELEC-029]
constrained_by: [A-LIB-1, A-PRM-1, A-UI-1]
hash: 81e666d46000
pins: [specification@0.10.28]
---

C1: A-LIB-1 MUST ship a Handheld sample in the start screen's gallery with a controller board, a front and back shell, caps, a display and a battery pocket.
C2: A-LIB-1 MUST ship it with every control placed and pin-mapped, the board routed with 0 errors and 0 unrouted, and 0 collisions in the assembly.
C3: A-PRM-1 MUST drive the board outline and the case outline from the same parameters for face style (Switch-like or Deck-like), screen size and control positions.
C4: A-UI-1 MUST open the sample as an independent copy that the member names and saves.
V1: Making the face 10 mm wider in a copy widens both board and case by 10 mm, and nothing fails to rebuild.
