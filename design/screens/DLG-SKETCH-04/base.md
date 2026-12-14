---
id: DLG-SKETCH-04
title: Project from part
status: active
version: 0.1.0
rev: 0
area: SKETCH
serves: [F-SKT-6]
satisfies: [F-SKT-6.AC3]
over: SCR-SKETCH-01
source: [SRC-15#p26, SRC-18#p32, SRC-22#p6]
maturity: draft
hash: 8af6fff3d1d1
pins: [definition@0.2.0]
---

E1: Part name | the clicked part | a dropdown changes to another part
E2: Feature list | the part's named features, such as "Outer V-slot, left", "End holes", "Mounting holes (4)" | a tick projects the feature at once; unticking removes it
E3: Search field | "Find a feature" | filters by name; shown when the list has more than 10 rows
E4: Done button | fixed label | closes the menu and keeps what is ticked
S1: state empty: the part has no named features → "This part has no named features · Click its edges or faces instead"
S2: state already projected: the feature is in the sketch → its row is ticked
I1: entry: Project ▸ From part, then click a part or pick it in the tree
I2: hovering a row highlights the feature on the part, also when it is hidden behind other geometry
A1: rows are check boxes with the feature's name
<!-- file: prose.md -->
A list for choosing a part's slots and holes by name when they are hard to click.
