---
id: SCR-ASM-04
title: Position panel
status: active
version: pending
rev: 2
maturity: draft
area: ASM
kind: Panel
serves: [F-ASM-4]
satisfies: [F-ASM-4.AC1, F-ASM-4.AC2, F-ASM-4.AC5]
hash: 388543113cfa
pins: [definition@0.12.4]
---

E1: Constraint buttons | selection | "Centre on", "Concentric", "Distance", "Align", "Equal spacing", "Symmetric", "Angle" and "Lock position"; those that do not fit the selection are hidden, and "Show all" reveals them with what to select; while a constraint is made or changed, only its own button is shown
E2: Value | constraint | Number field that accepts parameters, for "Distance", "Equal spacing" and "Angle"; "Straight", "Across" and "Up and down" choose how a distance is measured, "Level" and "One above the other" how parts are aligned
E3: Constraint list | part | In words: "Display is centred on Screen window", each with "Edit", "Turn off" and "Delete"; one that is off says so and has "Turn on"
E4: State | solver | "✓ Placed", "Partly placed: can slide left and right" or "Free"
E5: Conflict card | solver | The same card as in sketches, in the view beside the part, naming the constraints involved and saying what each choice removes: "Keep 12 · removes: …", "Remove another rule instead", "Keep 10 mm", "Show (10 mm), don't enforce it"
E6: Marks in the view | all parts of the open assembly | While the panel is open, or when the assembly has a positioning constraint: a free part is drawn faint and dashed with the tag "free", a partly placed one has a blue arrow for each way it can still go, and a placed one is drawn plainly; the tree says "Pi Zero · free"
S1: state nothing selected: → "Select a part to position"
S2: state lost reference: what a constraint holds to no longer exists → the constraint turns red with "Pick again"; the part stays where it was
I1: entry: "Position" in the toolbar, or a part's right-click menu
I2: The part that is picked first is the one that moves; the first click on it picks the whole part, another click on the same face picks that face, and an edge or a hole picks itself
I3: Enter adds the constraint and Escape goes back one step; a drag moves the part only in the ways that are still free
A1: The state is read out whenever it changes
