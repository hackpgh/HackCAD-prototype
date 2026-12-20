---
id: SCR-PARAM-04.CR-2
target: SCR-PARAM-04
kind: revision
version: 0.15.9
date: 2026-12-20
issue: "#46"
summary: "as built (#46): the condition sits on the Magnet holes cut that a pattern of steps repeats; replacement by another parameter; Only when on the history menu, disabled with a reason where no panel exists; Off at the moment above the row"
pins: [definition@0.10.1]
from: 50c5d5dcfa5e
to: 650e8ff8b284
---

## Clauses

@ E1 edit
~ Condition row | {+below a line, +}"Only [-when"-]{+when:"+} with a dropdown: Always, then each yes/no parameter{+ of the project or the part+} as "magnets = yes" and "magnets = no" | the last row of every feature's [-panel-]{+panel, before OK and Cancel+}
@ E2 edit
~ New yes/no parameter | the last entry of the [-dropdown-]{+dropdown, after a separator+} | opens DLG-PARAM-01 with Yes as the [-value-]{+value; the new parameter is added to the project at once and picked+}
@ E3 edit
~ Greyed history step | the feature's name and picture{+ in grey, not struck through, with a switch mark; the model tree row+} in grey | the hover text reads "Off: only when magnets = [-yes"-]{+yes"; a dependent step reads "Not built, because Magnet holes is off"+}
@ E4 edit
~ Only when entry | on a [-feature's-]{+step's+} right-click menu{+ in the history+} | opens the panel with the row [-focused-]{+focused; disabled, with the reason as its tooltip, on a sketch and on a step that has no panel+}
@ S2 edit
~ state off now: the condition is not met → the panel shows "Off at the moment" [-beside-]{+above+} the row and the fields stay editable

## Files

(none)
