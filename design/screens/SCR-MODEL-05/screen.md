---
id: SCR-MODEL-05
title: Extrude and Push-pull
status: active
version: 0.11.0
rev: 4
area: MODEL
maturity: draft
serves: [F-FEAT-1, F-FEAT-2 (E8 E9 S2 S3 S4 I3 I4), F-FEAT-8 (E7)]
satisfies: [F-FEAT-1.AC1, F-FEAT-1.AC2, F-FEAT-1.AC3, F-FEAT-1.AC4, F-FEAT-2.AC1, F-FEAT-2.AC2, F-FEAT-2.AC3, F-FEAT-2.AC4, F-FEAT-2.AC5]
source: [SRC-15#p10, SRC-15#p36, SRC-16#p5, SRC-16#p6, SRC-16#p12, SRC-18#p23, SRC-18#p24, SRC-20#p9, SRC-27#p7, SRC-27#p10]
hash: 5ba45a8b2023
pins: [definition@0.8.1, design@0.13.4]
---

E1: Profile | picked regions or faces | "2 regions", with a cross to clear.
E2: Distance | value field; "To face" beside it | accepts numbers, units, expressions and =name.
E3: Direction | One side, Symmetric, Two distances | Two distances adds a second field.
E4: Start | On the sketch, or Offset with a value | offset from the sketch plane or the picked face.
E5: Taper | angle, default 0° | + leans the sides in, − leans them out.
E6: Operation | New body, Join, Cut, Intersect, in a drop-down | on a sketch that lies on a face of a body, preselected from the side the extrude goes to (Join out of the body, Cut into it) until one is chosen in the list; a cut shows its icon on the value.
E7: Socket | section with "Part it holds", Depth and Fit | empty by default; not built yet, the panel has no Socket section.
E8: Arrow and floating value | a small arrow at the middle of the picked regions, along the normal of their sketch, with the distance in a small box beside its tip | drag the arrow, or type to replace the value; none on picked faces, and an arrow seen end on cannot be grabbed, so a click there picks.
E9: Ghost | translucent blue faces with dashed edges: the faces the step makes, and those it takes away whole | follows every input from the first valid one; also shown by Revolve, Sweep and Loft.
E10: OK and Cancel | at the bottom of the panel, always in the same place | Enter and Esc.
S1: nothing picked: the hint bar asks "Click a closed region or a flat face"; the panel shows no fields.
S2: cut: the ghost is the removed volume and the value has a cut icon (a red disc with a white minus).
S3: cannot be built: the ghost turns red, keeping the shape of the last one that could be built, the reason with what to do stands under the distance, for example "The sides meet before the end. Make the taper smaller, or the distance shorter.", and Enter does nothing; a step added before its ghost was ready is taken back after its rebuild with the same reason.
S4: ghost pending: the last ghost stays until the next is ready.
S5: matching regions: a card beside the pointer, "Select the matching one too?", with Yes and No.
S6: cut without contact: as S3, the panel says "Nothing to cut here." and "Turn the direction round, or move it onto the body."; a minus in the distance turns the direction round, there is no button for it.
I1: entry: E, or Push-pull or Extrude on the toolbar, with a region or face selected.
I2: Tab moves to the next field; typing replaces the value; clicking empty space never commits.
I3: dragging into the body switches Join to Cut; dragging out switches back; an operation picked by hand is not changed by dragging. A drag moves in steps that fit the zoom (0.1, 0.5, 1 or 5 mm; 1/32, 1/16, 1/8 or 1/4 in) and puts the focus in the distance, so typing replaces the dragged value.
I4: Enter or OK commits and selects the new step; Esc cancels the tool, after it has closed the properties where they lie over the view in a narrow window.
A1: every field has a label and a unit for screen readers; the result is announced: "Extrude 2 added, 12 mm".
