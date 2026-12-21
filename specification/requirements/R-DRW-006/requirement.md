---
id: R-DRW-006
title: Section and detail views on sheets
status: active
version: 0.2.0
rev: 0
page: REQ.DRW
slot: reqs
order: 6
source: [F-DRW-2.C1, F-DRW-2.C2, F-DRW-2.AC1]
constrained_by: [A-DRW-1, A-KERN-1, M-DRW-1]
design: [SCR-DRAW-01.S5, SCR-DRAW-01.I5]
requires: [R-DRW-002]
hash: 04a54e965a2a
pins: [specification@0.20.9]
---

C1: A-DRW-1 MUST make a section from a line through two points on a view, cutting the model with the plane through that line and square to the view.
C2: A-DRW-1 MUST hatch cut faces with lines at 45°, 3 mm apart on paper, and turn the hatching to 135° for the neighbouring body in an assembly.
C3: A-DRW-1 MUST label sections A-A, B-B and so on in the order they are made, skipping I, O and Q, and mark the cutting line with the letter and arrows that show the looking direction.
C4: A-DRW-1 MUST make a detail from a circle on a view at twice that view's scale or a scale the member sets, labelled "Detail B, 1:2" from the same series of letters.
C5: A-DRW-1 MUST move the cut with its view's geometry, so that a section through the centre of a hole stays through it when the hole moves.
C6: A-DRW-1 MUST refuse a line that does not cross the part, with "The line does not cross the part".
C7: A-DRW-1 MUST leave fasteners and shafts uncut when a section runs along their axis.
V1: A section of a known part has the right outline, hatching and label, and follows the model.
