---
id: R-DRW-006
title: Section and detail views on sheets
status: active
version: pending
rev: 1
page: REQ.DRW
slot: reqs
order: 6
source: [F-DRW-2.C1, F-DRW-2.C2, F-DRW-2.AC1]
constrained_by: [A-DRW-1, A-KERN-1, M-DRW-1]
design: [SCR-DRAW-01.S5, SCR-DRAW-01.I5, SCR-DRAW-01.I8, SCR-DRAW-01.I9]
requires: [R-DRW-002]
hash: 738623db1aaf
pins: [specification@0.20.9]
refs: [A-DRW-1]
---

C1: A-DRW-1 MUST make a section from a line through two points on a view, cutting the model with the plane through that line and square to the view.
C2: A-DRW-1 MUST hatch cut faces with lines at 45°, 3 mm apart on paper, turn the hatching to 135° for a body that touches one hatched at 45°, and shift it by half the pitch for a third that touches both.
C3: A-DRW-1 MUST label sections A-A, B-B and so on in the order they are made, skipping I, O and Q, and mark the cutting line with the letter and arrows that show the looking direction.
C4: A-DRW-1 MUST make a detail from a circle on a view at twice that view's scale or a scale the member sets, labelled "Detail B, 1:2" from the same series of letters.
C5: A-DRW-1 MUST move the cut with its view's geometry, so that a section through a corner or through the centre of a hole stays through it when that moves; when it is gone, the cut stays where it was last.
C6: A-DRW-1 MUST refuse a line that does not cross the part, with "The line does not cross the part", and a circle with nothing in it, with "There is nothing to show inside the circle".
C7: A-DRW-1 MUST leave the fasteners and shafts of the parts library uncut when a section runs along their axis.
C8: A-DRW-1 MUST let the place of the section decide which way it looks: in third angle the section stands on the side it is seen from, in first angle beyond the part.
C9: A-DRW-1 MUST take a section or a detail only from a flat view or from a section, and refuse an isometric view and a detail.
C10: A-DRW-1 MUST remove the sections and details taken from a view, with their dimensions, when that view is removed.
V1: A section of a known part has the right outline, hatching and label, and follows the model.
