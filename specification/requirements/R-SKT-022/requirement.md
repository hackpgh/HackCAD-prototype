---
id: R-SKT-022
title: Lock position in one step
status: active
version: 0.2.0
rev: 0
page: REQ.SKT
slot: reqs
order: 22
source: [F-SKT-4.C3, F-SKT-4.AC3]
constrained_by: [A-DOC-1, A-SOLV-1, A-UI-1]
requires: [R-SKT-002]
design: [SCR-SKETCH-01.I6]
hash: 6943099e1a55
pins: [specification@0.10.28]
---

C1: A-UI-1 MUST offer Lock position on the right-click menu of a sketch and of any shape in it.
C2: A-SOLV-1 MUST pin the shape where it is drawn, relative to the sketch origin, by fixing one of its points: the centre of a centred shape, or otherwise its lowest left point.
C3: A-SOLV-1 MUST pin the shape to a projected point instead, when one is selected together with it.
C4: A-SOLV-1 MUST add a rule that fixes the rotation as well, when the shape can still turn.
C5: A-SOLV-1 MUST leave every size as free as it was before.
C6: A-DOC-1 MUST record Lock position as one undo step and one row in the rule list, "Position is locked to the origin" or "Position is locked to" and the projected item's name.
C7: A-UI-1 MUST show Lock position in grey with "Already in place" when the shape's position is fully defined.
V1: A floating, sized rectangle is `defined` after one Lock position, and unchanged in place.
