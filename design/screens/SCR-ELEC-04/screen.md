---
id: SCR-ELEC-04
title: Linked board panel
status: active
version: pending
rev: 4
area: ELEC
source: [SRC-19#p5, SRC-16#p9, SRC-16#p22]
serves: [F-ELEC-1]
satisfies: [F-ELEC-1.AC2, F-ELEC-1.AC3, F-ELEC-1.AC6, F-ELEC-1.AC7]
maturity: draft
hash: 6a8ad61981c0
pins: [definition@0.12.4]
---

E1: Linked chip | "Linked · KiCad" | violet with a small lock, on the panel and in the tree on a row of its own under the board; hovering shows the path of the file, when it was saved and the last change
E2: Reload banner | the changes found | above the viewport: "Controller board reloaded from KiCad: 2 parts moved, 1 hole added." with Show changes and Dismiss; with nothing moved it says "no part and no hole changed"
E3: Last changes | added, removed and moved parts, holes and connectors, another height or size, and another outline or thickness | a list with one row for each, such as "Moved · SW1", "Moved · connector J1" and "Added · hole H5"; clicking a row zooms to it; Show changes in the banner brings it into view
E4: Make a copy | — | asks "The copy can be edited here and will no longer follow KiCad." with Make a copy and Cancel, in the line above the board
E5: Locate file | — | shown when the file is missing; picks the file's new place
E6: Parts | designator and height from the file | read-only; a height that nobody gave is marked, such as "U1 · 2 mm estimated"; clicking a row selects the part; below the list, under "Not taken from the file:", one sentence for everything that was left out or simplified, with its place in the file
S1: state up to date: no banner; the panel reads "✓ Up to date · saved 14:32", or the day when it was not saved today
S2: state missing: the file cannot be found → amber banner "Can't find pocket-arcade.kicad_pcb. Showing the version from 7 Dec." with Locate file
S3: state cannot reload: the changed file does not read → amber banner "The KiCad file changed but can't be read. Still showing the last good version." with Try again; the panel adds the first problem that was found; the next change of the file is read without a click
S4: state broken references: something that a step used is gone → the banner adds "1 step lost what it used: NAME (ITEM)." with the names of the step and of the item, and the step turns red in History
S5: state too many layers: the file has more than two copper layers → Make a copy is disabled with "This board has 4 copper layers. HackCAD boards have one or two."
S6: state reload undone: the board was put back with Undo → the panel reads "The KiCad file is not the one shown, as a reload was undone." with Reload; nothing is reloaded until the file changes again or Reload is clicked
S7: state on another computer: the path leads to another computer → "pocket-arcade.kicad_pcb is on another computer, which is asked only when you click Reload." with the version that is shown, and Reload
I1: entry: selecting a linked board
I2: an editing tool used on the board shows "This board comes from KiCad. Change it there, or click Make a copy."
I3: exit: Make a copy adds "Controller board (copy)" to the tree, selected; the linked board stays in the project
A1: the banner is announced when it appears and stays until it is dismissed
