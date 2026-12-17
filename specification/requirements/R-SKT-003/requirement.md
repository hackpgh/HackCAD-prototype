---
id: R-SKT-003
title: Dragging moves geometry only where its rules allow
status: active
version: 0.2.0
rev: 0
page: REQ.SKT
slot: reqs
order: 3
source: [F-SKT-3.C1, F-SKT-5.C3]
constrained_by: [A-DOC-1, A-SOLV-1]
requires: [R-SKT-001, R-SKT-002]
hash: 987258a9709f
pins: [specification@0.10.27]
---

C1: A-SOLV-1 MUST move a dragged point as close to the requested position as the sketch's constraints allow, and keep every constraint met as R-SKT-001.C3 states.
C2: A-SOLV-1 MUST leave fully defined geometry in place when it is dragged.
C3: A-SOLV-1 MUST NOT flip an arc's direction or a shape's orientation during a drag whose steps are at most 5 mm.
C4: A-SOLV-1 MUST return finite coordinates for every drag step.
C5: A-DOC-1 MUST record one drag, from press to release, as one undo step.
V1: Ten thousand random drags over the fixture sketches end with all rules met, finite coordinates and unchanged orientations.
