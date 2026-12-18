---
id: SCR-MODEL-05
title: Extrude and Push-pull
status: active
version: 0.10.9
rev: 3
area: MODEL
maturity: draft
serves: [F-FEAT-1, F-FEAT-2 (E8 E9 S2 S3 S4 I3 I4), F-FEAT-8 (E7)]
satisfies: [F-FEAT-1.AC1, F-FEAT-1.AC2, F-FEAT-1.AC3, F-FEAT-1.AC4, F-FEAT-2.AC1, F-FEAT-2.AC2, F-FEAT-2.AC3, F-FEAT-2.AC4, F-FEAT-2.AC5]
source: [SRC-15#p10, SRC-15#p36, SRC-16#p5, SRC-16#p6, SRC-16#p12, SRC-18#p23, SRC-18#p24, SRC-20#p9, SRC-27#p7, SRC-27#p10]
hash: ce0c920e300d
pins: [definition@0.5.1]
---

E1: Profile | picked regions or faces | "2 regions", with a cross to clear.
E2: Distance | value field; "To face" beside it | accepts numbers, units, expressions and =name.
E3: Direction | One side, Symmetric, Two distances | Two distances adds a second field.
E4: Start | On the sketch, or Offset with a value | offset from the sketch plane or the picked face.
E5: Taper | angle, default 0° | + leans the sides in, − leans them out.
E6: Operation | New body, Join, Cut, Intersect, in a drop-down | preselected from the drag direction and shown by its icon on the value.
E7: Socket | section with "Part it holds", Depth and Fit | empty by default; not built yet, the panel has no Socket section.
E8: Arrow and floating value | on the region in the viewport | drag, or type to replace the value; not built yet: the distance is typed in the panel.
E9: Ghost | dashed translucent blue shape of the result | follows every input; not built yet: the step shows in the view once it is added.
E10: OK and Cancel | at the bottom of the panel, always in the same place | Enter and Esc.
S1: nothing picked: the hint bar asks "Click a closed region or a flat face"; the panel shows no fields.
S2: cut: the ghost is the removed volume and the value has a cut icon; not built yet, as E9.
S3: cannot be built: the step is taken back after its rebuild, and the reason with what to do stands under the distance, for example "The sides meet before the end. Make the taper smaller, or the distance shorter."; no red ghost.
S4: ghost pending: the last ghost stays until the next is ready; not built yet, as E9.
S5: matching regions: a card beside the pointer, "Select the matching one too?", with Yes and No.
S6: cut without contact: the step is taken back and the panel says "Nothing to cut here." and "Turn the direction round, or move it onto the body."; a minus in the distance turns the direction round, there is no button for it.
I1: entry: E, or Push-pull or Extrude on the toolbar, with a region or face selected.
I2: Tab moves to the next field; typing replaces the value; clicking empty space never commits.
I3: dragging into the body switches Join to Cut; dragging out switches back; an operation picked by hand is not changed by dragging; not built yet, the operation is chosen in the drop-down.
I4: Enter or OK commits and selects the new step; Esc cancels the tool, after it has closed the properties where they lie over the view in a narrow window.
A1: every field has a label and a unit for screen readers; the result is announced: "Extrude 2 added, 12 mm".
