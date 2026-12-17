---
id: R-PRM-005
title: The Parameters panel
status: active
version: 0.10.10
rev: 1
page: REQ.PRM
slot: reqs
order: 5
source: [F-PRM-1.C3, F-PRM-1.C7, F-PRM-1.AC2]
constrained_by: [A-UI-1]
requires: [R-PRM-003, R-PRM-004]
design: [SCR-PARAM-01]
hash: 41c70faddafe
pins: [specification@0.10.15]
refs: [A-UI-1]
---

C1: A-UI-1 MUST open the panel from Parameters on the toolbar, and from the command search.
C2: A-UI-1 MUST show for each parameter its name, its formula, its result with the unit, and the number of places that use it.
C3: A-UI-1 MUST add an empty row on + Add with the name field focused, and open the next empty row when Enter completes one.
C4: A-UI-1 MUST create a yes/no parameter when yes or no is typed as the value, and show it as a Yes / No switch.
C5: A-UI-1 MUST let the member make, name, reorder and remove groups, and drag parameters between them.
C6: A-UI-1 MUST apply an edit on Enter or when the field loses focus, and rebuild the model.
C7: A-UI-1 MUST show in red, with the reason, a row whose formula cannot be worked out.
C8: A-UI-1 MUST filter the rows by name while text is typed in the search field.
C9: A-UI-1 MUST show "No named values yet · Add your main sizes first, like width or wall" in an empty project.
C10: A-UI-1 MUST remove a group without removing its parameters, which move to the project's ungrouped ones.
C11: A-UI-1 MUST keep a row that is being typed when the panel closes or the project changes, and show it again when the panel opens.
V1: The ten Gridfinity values are typed with the keyboard alone, and the rows are read back.
