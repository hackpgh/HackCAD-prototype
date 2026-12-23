---
id: SCR-LIB-02
title: Insert and join panel
status: active
version: pending
rev: 3
area: LIB
maturity: draft
serves: [F-LIB-2]
satisfies: [F-LIB-2.AC1, F-LIB-2.AC2, F-LIB-2.AC4, F-LIB-2.AC5, F-LIB-2.AC6, F-LIB-2.AC7]
source: [SRC-15#p37, SRC-15#p51, SRC-16#p14, SRC-16#p15, SRC-18#p40, SRC-23#p10]
hash: de706957e0db
pins: [definition@0.11.2]
refs: [SCR-LIB-01]
---

E1: Size | list from the part's size table | the most used size in the space is preselected.
E2: Settings | the part's open settings | "Length = rail_len"; locked ones are shown with a lock.
E3: Insert as | Reference, Part, Footprint, and Insert | one line explains the choice and says whether the part is in the parts list and in exports: "Footprint: cuts its holes into the part it sits on · in the parts list, not exported"; Insert puts the part at the origin as a part of its own, one step of undo.
E4: Snap marks | in the viewport | small frames on the part's connectors, and highlights on matching holes, axes and faces.
E5: Ghost cut | Footprint only | red-tinted ghost of the material that will be removed, follows the drag.
E6: Join proposal | chip beside the part after the drop | "Fixed: flange on this face, shaft in this hole · Enter · Tab for next".
E7: Holes in | list of hosts | Footprint only; the touched body is ticked.
E8: Mode chip | on the part's row in the tree, after its name | "NEMA 17 stepper · Footprint"; Insert as in the row's menu changes it.
E9: Travel envelope | switch on machine references | shows the space in which the machine moves.
S1: dragging over nothing: the part follows the pointer on the ground plane.
S2: matched: part and target light up in the same colour, with a line between them.
S3: nothing to cut: "Two holes miss the part"; amber, and Enter still works.
S4: reference: the part is grey and see-through with a lock icon.
S5: not joined: the part's row says "free".
I1: entry: dragging a card from SCR-LIB-01.
I2: Enter accepts, Tab shows the next option, Shift+Tab the one before, Esc leaves the part where it is, and a second Esc removes it.
I3: changing the mode later adds or removes the cut and the parts-list entry.
I4: moving the part moves its cut.
A1: proposals are announced ("Option 1 of 3: fixed, shaft in hole"); parts can be placed with typed X, Y and Z.
