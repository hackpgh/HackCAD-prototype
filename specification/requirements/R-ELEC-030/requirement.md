---
id: R-ELEC-030
title: Handheld sample project
status: active
version: pending
rev: 1
page: REQ.ELEC
slot: reqs
order: 30
source: [F-ELEC-5.C7, F-ELEC-5.AC10, SRC-15#p28, SRC-19#p27]
requires: [R-ELEC-013, R-ELEC-027, R-ELEC-028, R-ELEC-029]
constrained_by: [A-LIB-1, A-PRM-1, A-UI-1]
hash: cae9cadf91f4
pins: [specification@0.21.4]
refs: [A-LIB-1, A-PRM-1, A-UI-1]
---

C1: A-LIB-1 MUST ship a Handheld sample in the start screen's gallery with a controller board, a front and back shell, caps, a display drawn to a published 5 inch panel and a battery pocket.
C2: A-LIB-1 MUST ship it with all 11 controls placed from their openings in the case and pin-mapped, the board routed with 0 errors and 0 unrouted, and 0 collisions in the assembly.
C3: A-PRM-1 MUST drive the board outline and the case outline from the same parameters for face style (the variants Switch-like and Deck-like), screen size and control positions.
C4: A-UI-1 MUST open the sample as an independent copy without a file, which the member names when saving it.
C5: A-LIB-1 MUST say in the sample's description that nobody has printed or built it and that traces may need routing again after a change.
V1: Making the face 10 mm wider in a copy widens both board and case by 10 mm, and nothing fails to rebuild.
V2: After a change that moves controls, the design check names the connections to route again.
