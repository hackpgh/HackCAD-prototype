---
id: DLG-LIB-01
title: Publish as template
status: active
version: 0.17.0
rev: 2
area: LIB
maturity: draft
serves: [F-LIB-3]
satisfies: [F-LIB-3.AC1, F-LIB-3.AC2, F-LIB-3.AC3]
source: [SRC-16#p15, SRC-18#p31, SRC-25#p17]
hash: c97c10178285
pins: [definition@0.12.1, design@0.17.1]
refs: [SCR-LIB-01]
---

E1: Part, name, shelf and tags | fields | the part list holds the open project's parts, the chosen one first; the shelf list comes from the project type's shelves.
E2: Library | "My library" or "Space library" | Space library is off when no space folder is chosen in Settings.
E3: Settings others can change | one row per parameter with a tick, a label, and an optional smallest and largest value | none is ticked at first; unticked ones show a lock; an inserted copy keeps to the smallest and largest value.
E4: Sizes | table of named rows, with Add size and Remove size | one column per ticked setting; each row is built in the background and gets a tick or "Does not build" with the reason in its tip.
E5: Snap points | list with names | click a hole, axis or face in the viewport to add one. Not built yet: a muted line in the dialog says that snap points, the cut and the picture come in a later version.
E6: Cuts into its host | steps picked as the footprint | optional. Not built yet (see E5).
E7: Dimension source | field | plain text, "Measured by me" as its placeholder; a link is not offered, because the library shows sources as plain text only.
E8: Picture | taken from the current view | "Take again". Not built yet (see E5).
E9: Publish | button | "Send for approval" when the space asks for approval; off, with the reason in its tip, while sizes are built, without a name, or when a size fails; afterwards a line says where the template went and Cancel becomes Close.
S1: no parameters: "Add at least one parameter to let others change the size · Parameters", the link opening the Parameters panel; publishing with everything locked is possible.
S2: a size fails: the row is red with the failing step; Publish is off.
S3: the name exists on the shelf: the owner reads "<name> is yours already: this publishes a new version of it"; other members read "<name> is already there, shared by <owner> · Choose another name" and Publish is off.
S4: library not writable: "You can't write to the space library · Save to My library".
I1: entry: Project ▸ Publish as template…, "Publish a part to this shelf" on an empty shelf (SCR-LIB-01 S2), or Make template… in the Parameters panel's menu.
A1: the tables can be filled by keyboard.
