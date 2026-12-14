---
id: SCR-ELEC-04
title: Linked board panel
status: active
version: 0.1.0
rev: 0
area: ELEC
source: [SRC-19#p5, SRC-16#p9, SRC-16#p22]
serves: [F-ELEC-1]
satisfies: [F-ELEC-1.AC2, F-ELEC-1.AC3, F-ELEC-1.AC6, F-ELEC-1.AC7]
maturity: draft
hash: ea696408f343
pins: [definition@0.2.0]
---

E1: Linked chip | "Linked · KiCad" | violet, on the panel and beside the board in the tree; hovering shows the file's path and its last change
E2: Reload banner | the changes found | above the viewport: "Controller board reloaded from KiCad: 2 parts moved, 1 hole added." with Show changes and Dismiss
E3: Show changes | added, removed and moved parts, holes and connectors | a list; clicking a row zooms to it
E4: Make a copy | — | asks "The copy can be edited here and will no longer follow KiCad." with Make a copy and Cancel
E5: Locate file | — | shown when the file is missing; picks the file's new place
E6: Parts list | designator, part and height from the file | read-only; a height that was estimated is marked "estimated"
S1: state up to date: no banner; the panel reads "Up to date · saved 14:32"
S2: state missing: the file cannot be found → amber banner "Can't find pocket-arcade.kicad_pcb. Showing the version from 7 Dec." with Locate file
S3: state cannot reload: the changed file does not read → amber banner "The KiCad file changed but can't be read. Still showing the last good version." with Try again
S4: state broken references: something the case relied on is gone → the banner adds "1 opening lost its connector: USB-C." and the feature turns red in History
S5: state too many layers: the file has more than two copper layers → Make a copy is disabled with "This board has 4 copper layers. HackCAD boards have one or two."
I1: entry: selecting a linked board
I2: an editing tool used on the board shows "This board comes from KiCad. Change it there, or click Make a copy."
I3: exit: Make a copy adds "Controller board (copy)" to the tree, selected; the linked board stays in the project
A1: the banner is announced when it appears and stays until it is dismissed
<!-- file: prose.md -->
This panel and its banner belong to a board that is linked from KiCad. They show where the board comes from, what the last reload changed, and how to take an editable copy.
