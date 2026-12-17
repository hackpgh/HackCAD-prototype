---
id: R-SKT-017
title: Every rule is listed in plain words
status: active
version: 0.2.0
rev: 0
page: REQ.SKT
slot: reqs
order: 17
source: [F-SKT-3.C4, F-SKT-3.AC2, F-SKT-3.AC3]
constrained_by: [A-SOLV-1, A-UI-1]
requires: [R-SKT-001, R-SKT-016]
design: [SCR-SKETCH-02, UXR-SKETCH-004]
hash: 6edb683b684f
pins: [specification@0.10.15]
---

C1: A-SOLV-1 MUST produce for each constraint a sentence built from the names of its items and the rule, such as "Top edge is horizontal", "Left edge and right edge are parallel" or "Corners A are equal".
C2: A-SOLV-1 MUST name the edges of a rectangle Top edge, Bottom edge, Left edge and Right edge, and other items by kind and order, such as "Line 2" or "Circle 1", unless the member has renamed them.
C3: A-UI-1 MUST list the constraints of the selected items, or of the whole sketch when nothing is selected, grouped by item.
C4: A-UI-1 MUST highlight the geometry a rule ties together while its row is hovered.
C5: A-UI-1 MUST remove a constraint with its row's bin button or with Delete, as one undo step, and re-solve.
C6: A-SOLV-1 MUST produce the sentences from translatable templates.
V1: The sentences of a sketch holding every constraint type are compared with the expected list.
