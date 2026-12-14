---
id: SCR-MODEL-05
title: Extrude and Push-pull
status: active
version: 0.1.0
rev: 0
area: MODEL
maturity: draft
serves: [F-FEAT-1, F-FEAT-2 (E8 E9 S2 S3 S4 I3 I4), F-FEAT-8 (E7)]
satisfies: [F-FEAT-1.AC1, F-FEAT-1.AC2, F-FEAT-1.AC3, F-FEAT-1.AC4, F-FEAT-2.AC1, F-FEAT-2.AC2, F-FEAT-2.AC3, F-FEAT-2.AC4, F-FEAT-2.AC5]
source: [SRC-15#p10, SRC-15#p36, SRC-16#p5, SRC-16#p6, SRC-16#p12, SRC-18#p23, SRC-18#p24, SRC-20#p9, SRC-27#p7, SRC-27#p10]
hash: 8fab06a9a6a5
pins: [definition@0.2.0]
---

E1: Profile | picked regions or faces | "2 regions", with a cross to clear.
E2: Distance | value field; "To face" beside it | accepts numbers, units, expressions and =name.
E3: Direction | One side, Symmetric, Two distances | Two distances adds a second field.
E4: Start | On the sketch, or Offset with a value | offset from the sketch plane or the picked face.
E5: Taper | angle, default 0° | + leans the sides in, − leans them out.
E6: Operation | New body, Join, Cut, Intersect | preselected from the drag direction and shown by its icon on the value.
E7: Socket | section with "Part it holds", Depth and Fit | empty by default.
E8: Arrow and floating value | on the region in the viewport | drag, or type to replace the value.
E9: Ghost | dashed translucent blue shape of the result | follows every input.
E10: OK and Cancel | at the bottom of the panel, always in the same place | Enter and Esc.
S1: nothing picked: the hint bar asks "Click a closed region or a flat face"; the panel shows no fields.
S2: cut: the ghost is the removed volume and the value has a cut icon.
S3: cannot be built: red ghost, and the reason under the field, for example "Taper too steep: the sides meet before 26 mm".
S4: ghost pending: the last ghost stays until the next is ready.
S5: matching regions: a card beside the pointer, "Select the matching one too?", with Yes and No.
S6: cut without contact: "Nothing to cut here · Turn the direction round".
I1: entry: E, or Push-pull or Extrude on the toolbar, with a region or face selected.
I2: Tab moves to the next field; typing replaces the value; clicking empty space never commits.
I3: dragging into the body switches Join to Cut; dragging out switches back; an operation picked by hand is not changed by dragging.
I4: Enter or OK commits and selects the new step; Esc cancels the tool.
A1: every field has a label and a unit for screen readers; the result is announced: "Extrude 2 added, 12 mm".
<!-- file: prose.md -->
One panel serves Extrude and Push-pull. On a sketch region it makes a new solid; on a face of a body it moves that face. All tools of the Model tab share its frame: fields in the right panel, the main value floating in the viewport, OK and Cancel in the same place.
