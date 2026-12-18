---
id: DLG-SKETCH-04.CR-2
target: DLG-SKETCH-04
kind: correction
version: 0.10.9
date: 2026-12-18
issue: "#232"
summary: "design audit (#232): as built — SCR-MODEL-01 E7 label place and I4 Shift+click; SCR-MODEL-05 not-built parts and failure texts; DLG-SKETCH-04 features and entry; DLG-MODEL-01 repair landed"
pins: [definition@0.5.1]
from: 3f906cf4d104
to: 3e8ca9e3772f
---

## Clauses

@ E1 edit
~ Part name | the clicked part | a [-dropdown-]{+drop-down+} changes to another part
@ E2 replace
- Feature list | the part's named features, such as "Outer V-slot, left", "End holes", "Mounting holes (4)" | a tick projects the feature at once; unticking removes it
+ Feature list | the part's named features: its holes, slots and patterns, and any step the maker gave a name of its own, such as "Outer V-slot, left", "End holes", "Mounting holes (4)" (the number is how many shapes it has) | a tick brings all edges of the feature into the sketch at once, as one step to undo; unticking takes them out; a feature of a switched-off step, of a step after the rollback bar or of a step built from this sketch is not listed
@ S2 edit
~ state already projected: the feature is in the sketch → its row is [-ticked-]{+ticked, tooltip "Ticked: all edges of it are in the sketch"+}
@ I1 replace
- entry: Project ▸ From part, then click a part or pick it in the tree
+ entry: the arrow beside Project ▸ From part (also "Project from part" in the command search); the hint bar says "Click a part to list its named features · Esc ends the tool"; a click on a part opens the card beside the point clicked, inside the view and clear of the cube and its buttons; picking the part in the model tree is not built yet; library parts are not listed yet
@ I2 edit
~ [-hovering a-]{+the+} row [-highlights-]{+under+} the{+ pointer or with the focus outlines its+} feature on the [-part,-]{+part in the accent colour, over everything,+} also when it is hidden behind other geometry

## Files

(none)
