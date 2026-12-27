---
id: SCR-LIB-02
title: Insert and join panel
status: active
version: 0.17.1
rev: 5
area: LIB
maturity: draft
serves: [F-LIB-2]
satisfies: [F-LIB-2.AC1, F-LIB-2.AC2, F-LIB-2.AC4, F-LIB-2.AC5, F-LIB-2.AC6, F-LIB-2.AC7, F-LIB-2.AC8]
source: [SRC-15#p37, SRC-15#p51, SRC-16#p14, SRC-16#p15, SRC-18#p40, SRC-23#p10]
hash: 5724591ce635
pins: [definition@0.12.3, design@0.17.2]
refs: [SCR-LIB-01]
---

E1: Size | list from the part's size table | the most used size in the space is preselected.
E2: Settings | the part's open settings | "Length = rail_len"; locked ones are shown with a lock.
E3: Insert as | Reference, Part, Footprint, and Insert | one line explains the choice and says whether the part is in the parts list and in exports: "Footprint: cuts its holes into the part it sits on · in the parts list, not exported"; Insert puts the part at the origin as a part of its own, one step of undo.
E4: Snap marks | in the viewport | small frames on the part's connectors, and highlights on matching holes, axes and faces.
E5: Ghost cut | Footprint only | red-tinted ghost of the material that will be removed, seen through the host, with the gap of each hole's fit and without a hole that is there already; it follows the drag, and stays after the drop until Enter or Esc.
E6: Join proposal | chip beside the part after the drop | "Fixed: flange on this face, shaft in this hole · Enter · Tab for next".
E7: Holes in | list of hosts | Footprint only; the touched body is ticked. Not built yet: the holes go into the body the part was dropped on.
E8: Mode chip | on the part's row in the tree, at the right of its name | "Footprint", with "· free" when the part is not joined; a click on the chip, or Insert as in the row's menu, changes it, and each entry says whether the part is in the parts list and exported: "Reference · not in the parts list, not exported".
E9: Travel envelope | switch in the chip's and the row's menu of a machine, on by default | shows the space in which the machine moves as a see-through box with dashed edges; amber, with "In the travel box: …" and the names, when bodies reach into it.
S1: dragging over nothing: the part follows the pointer on the ground plane, or across the view where the ground is not in sight.
S2: matched: part and target light up in the same colour, with a line between them.
S3: nothing to cut: "Two holes miss the part"; amber, and Enter still works.
S4: reference: the part is grey and see-through with a lock icon.
S5: not joined: the part's row says "free".
I1: entry: dragging a card, or the picture of the details, from SCR-LIB-01 onto a face of the model, or beside it.
I2: after the drop a click moves the part, Enter accepts, Tab shows the next option, Shift+Tab the one before, Esc leaves the part where it is, and a second Esc removes it.
I3: changing the mode later adds or removes the cut and the parts-list entry.
I4: moving the part moves its cut.
A1: proposals are announced ("Option 1 of 3: fixed, shaft in hole"); parts can be placed with typed X, Y and Z.
