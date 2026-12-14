---
id: SCR-ASM-04
title: Position panel
status: active
version: 0.1.0
rev: 0
maturity: draft
area: ASM
kind: Panel
serves: [F-ASM-4]
satisfies: [F-ASM-4.AC1, F-ASM-4.AC2, F-ASM-4.AC5]
hash: 5cca7812591a
pins: [definition@0.2.0]
---

E1: Constraint buttons | selection | Centre on, Concentric, Distance, Align, Equal spacing, Symmetric, Angle and Lock position; those that do not fit the selection are hidden, and Show all reveals them with what to select
E2: Value | constraint | Number field that accepts parameters, for Distance, Equal spacing and Angle
E3: Constraint list | part | In words: "Display is centred on Screen window", each with Edit, Turn off and Delete
E4: State | solver | "Placed", "Partly placed: can slide left and right" or "Free"
E5: Conflict card | solver | The same card as in sketches, naming the constraints involved
S1: state nothing selected: → "Select a part to position"
S2: state lost reference: the opening no longer exists → the constraint turns red with Pick again; the part stays where it was
I1: entry: Position in the toolbar, or a part's right-click menu
A1: The state is read out whenever it changes
<!-- file: prose.md -->
Positions whole parts with the words members know from sketches.
