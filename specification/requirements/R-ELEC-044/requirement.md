---
id: R-ELEC-044
title: Overlap marks and the fix chip
status: active
version: 0.2.0
rev: 0
page: REQ.ELEC
slot: reqs
order: 44
source: [F-ELEC-4.C8, F-ELEC-4.AC6, F-ELEC-4.AC8, SRC-15#p32, SRC-21#p11, SRC-28#p14]
requires: [R-ELEC-016, R-ELEC-018, R-ELEC-043]
constrained_by: [A-ELEC-1, A-ELEC-2, A-REND-1, A-CAM-3, A-UI-1]
design: [SCR-ELEC-02.E11, SCR-ELEC-02.S6, SCR-ELEC-05.E7, SCR-ELEC-05.E8, SCR-ELEC-05.S7, SCR-ELEC-05.A1, UXR-ELEC-002, UXR-ELEC-003]
hash: b40a45fde772
pins: [specification@0.10.15]
---

C1: A-ELEC-1 MUST report an overlap wherever copper of two nets touches or is closer than the clearance, with both nets, the area and the part whose move caused it, and none where traces of one net meet.
C2: A-REND-1 MUST draw each overlap as a red hatched area while the part is still being dragged.
C3: A-UI-1 MUST put a chip beside each overlap with the first fix and "more ▾" for the other two, and list the same three fixes in the card under the board.
C4: A-ELEC-2 MUST provide the three fixes in this order: move the part back to where it was before the drag, route the two traces again, and make a jumper.
C5: A-UI-1 MUST offer a fix only when it clears the overlap, and say "No other path" or "No room for a jumper" otherwise.
C6: A-ELEC-1 MUST restore the board to its exact state before the drag when the part is moved back.
C7: A-CAM-3 MUST refuse to post a job while its board has an overlap, with the count, and A-UI-1 disables Mill this board with "Clear 1 overlap first."
V1: Dragging S1 next to the sensor hatches its GND trace over A0; Move S1 back restores the board byte for byte.
