---
id: DLG-SKETCH-04
title: Project from part
status: active
version: 0.10.9
rev: 2
area: SKETCH
serves: [F-SKT-6]
satisfies: [F-SKT-6.AC3]
over: SCR-SKETCH-01
source: [SRC-15#p26, SRC-18#p32, SRC-22#p6]
maturity: draft
hash: 3e8ca9e3772f
pins: [definition@0.5.1]
---

E1: Part name | the clicked part | a drop-down changes to another part
E2: Feature list | the part's named features: its holes, slots and patterns, and any step the maker gave a name of its own, such as "Outer V-slot, left", "End holes", "Mounting holes (4)" (the number is how many shapes it has) | a tick brings all edges of the feature into the sketch at once, as one step to undo; unticking takes them out; a feature of a switched-off step, of a step after the rollback bar or of a step built from this sketch is not listed
E3: Search field | "Find a feature" | filters by name; shown when the list has more than 10 rows
E4: Done button | fixed label | closes the menu and keeps what is ticked
S1: state empty: the part has no named features → "This part has no named features · Click its edges or faces instead"
S2: state already projected: the feature is in the sketch → its row is ticked, tooltip "Ticked: all edges of it are in the sketch"
I1: entry: the arrow beside Project ▸ From part (also "Project from part" in the command search); the hint bar says "Click a part to list its named features · Esc ends the tool"; a click on a part opens the card beside the point clicked, inside the view and clear of the cube and its buttons; picking the part in the model tree is not built yet; library parts are not listed yet
I2: the row under the pointer or with the focus outlines its feature on the part in the accent colour, over everything, also when it is hidden behind other geometry
A1: rows are check boxes with the feature's name
