---
id: DLG-LIB-01.CR-2
target: DLG-LIB-01
kind: correction
version: pending
date: 2026-12-23
issue: "#59"
summary: "as built (#59): Publish as template opens from Project, the empty shelf and the Parameters menu; part and shelf lists, My or Space library, sizes with Does not build, plain-text source; picture, test print and tolerance not built yet"
pins: [definition@0.11.2]
from: 2ebb7e3e6eae
to: c97c10178285
---

## Clauses

@ E1 edit
~ [-Name,-]{+Part, name,+} shelf and tags | fields | the {+part list holds the open project's parts, the chosen one first; the +}shelf list comes from the [-chosen-]{+project+} [-library.-]{+type's shelves.+}
@ E2 replace
- Library | My library or the space's library | the space's name is shown.
+ Library | "My library" or "Space library" | Space library is off when no space folder is chosen in Settings.
@ E3 edit
~ Settings others can change | one row per parameter with a tick, a label, and an optional smallest and largest value | {+none is ticked at first; +}unticked ones show a [-lock.-]{+lock; an inserted copy keeps to the smallest and largest value.+}
@ E4 edit
~ Sizes | table of named [-rows-]{+rows, with Add size and Remove size+} | one column per ticked setting; each row is built in the background and gets a tick or [-a-]{+"Does+} [-red-]{+not+} [-mark.-]{+build" with the reason in its tip.+}
@ E5 edit
~ Snap points | list with names | click a hole, axis or face in the viewport to add one.{+ Not built yet: a muted line in the dialog says that snap points, the cut and the picture come in a later version.+}
@ E6 edit
~ Cuts into its host | steps picked as the footprint | optional.{+ Not built yet (see E5).+}
@ E7 edit
~ Dimension source | field | {+plain text, +}"Measured by me" [-or-]{+as its placeholder;+} a [-link.-]{+link is not offered, because the library shows sources as plain text only.+}
@ E8 edit
~ Picture | taken from the current view | "Take again".{+ Not built yet (see E5).+}
@ E9 replace
- Publish | button | "Send for approval" when the space asks for approval.
+ Publish | button | "Send for approval" when the space asks for approval; off, with the reason in its tip, while sizes are built, without a name, or when a size fails; afterwards a line says where the template went and Cancel becomes Close.
@ S1 edit
~ no parameters: "Add at least one parameter to let others change the [-size",-]{+size+} [-with-]{+·+} [-a-]{+Parameters", the+} link [-to-]{+opening+} [-Parameters;-]{+the Parameters panel;+} publishing with everything locked is possible.
@ S3 edit
~ the name exists on the shelf: the owner [-can-]{+reads+} [-publish-]{+"<name> is yours already: this publishes+} a new [-version;-]{+version of it";+} other members [-must-]{+read+} [-pick-]{+"<name> is already there, shared by <owner> · Choose+} another [-name.-]{+name" and Publish is off.+}
@ I1 edit
~ entry: [-Library-]{+Project+} ▸ Publish as [-template,-]{+template…, "Publish a part to this shelf" on an empty shelf (SCR-LIB-01 S2),+} or Make [-template-]{+template…+} in the Parameters [-panel.-]{+panel's menu.+}

## Files

(none)
