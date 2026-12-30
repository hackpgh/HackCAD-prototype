---
id: SCR-MACH-04
title: Mark as machined
status: active
version: 0.17.4
rev: 4
maturity: draft
area: MACH
serves: [F-MACH-4]
satisfies: [F-MACH-4.AC1, F-MACH-4.AC2]
source: [SRC-22#p8]
hash: 098a22cf17df
pins: [definition@0.12.4, design@0.17.4]
---

E1: Finish | — | "Ra 0.8", "Ra 1.6", "Ra 3.2", "Ra 6.3" with "smooth as ground" to "visible tool marks", and "Another value" with a field for Ra in µm; Ra 3.2 is chosen at first
E2: Faces list | marked faces | name and finish, with "Remove mark" below for the chosen one; hover highlights; empty it says "No face is marked yet · Click the faces in the model that a machine will cut to size"; a mark whose face is gone or changed stays in the list and says so
E3: Tint and symbol | marked faces in the view | pale green with a small finish symbol
S1: state nothing selected: → "Pick the faces that will be machined"
I1: entry: select faces ▸ "Mark as machined", or start the tool and click the faces; from another workspace the tool goes to Model; OK marks them with the finish
I2: click a marked face again in the tool → removes its mark
I3: "Show machined faces" in the view menu → tint on or off; on at first
I4: choose a marked face in the list → the finish shows its own and changes it
I5: marks to check are said in the status bar, "1 machined face to check"; a click there opens the list
A1: the symbol and not only the tint shows the mark
