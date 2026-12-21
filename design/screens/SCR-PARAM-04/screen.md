---
id: SCR-PARAM-04
title: Condition row
status: active
version: 0.15.9
rev: 2
area: PARAM
serves: [F-PRM-4]
satisfies: [F-PRM-4.AC1, F-PRM-4.AC2]
source: [SRC-15#p29, SRC-18#p31, SRC-18#p32, SRC-25#p12]
maturity: draft
hash: 650e8ff8b284
pins: [definition@0.10.2, design@0.15.10]
refs: [DLG-PARAM-01, DLG-PARAM-02]
---

E1: Condition row | below a line, "Only when:" with a dropdown: Always, then each yes/no parameter of the project or the part as "magnets = yes" and "magnets = no" | the last row of every feature's panel, before OK and Cancel
E2: New yes/no parameter | the last entry of the dropdown, after a separator | opens DLG-PARAM-01 with Yes as the value; the new parameter is added to the project at once and picked
E3: Greyed history step | the feature's name and picture in grey, not struck through, with a switch mark; the model tree row in grey | the hover text reads "Off: only when magnets = yes"; a dependent step reads "Not built, because Magnet holes is off"
E4: Only when entry | on a step's right-click menu in the history | opens the panel with the row focused; disabled, with the reason as its tooltip, on a sketch and on a step that has no panel
S1: state always: no condition → the row reads "Always"
S2: state off now: the condition is not met → the panel shows "Off at the moment" above the row and the fields stay editable
S3: state parameter deleted: → DLG-PARAM-02 lists the condition as a use; replacing it by its value leaves the feature always on, or suppressed
I1: changing the row previews the model at once
A1: the greyed step is announced as "Magnet holes, off, only when magnets is yes"
