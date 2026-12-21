---
id: DLG-PRINT-01
title: Printer picker and printer profile
status: active
version: 0.16.1
rev: 2
maturity: draft
area: PRINT
serves: [F-PRT-1]
satisfies: [F-PRT-1.AC1, F-PRT-1.AC2, F-PRT-1.AC4, F-PRT-1.AC5]
source: [SRC-24#p22, SRC-27#p23, SRC-18#p5]
hash: b08b7ccefbc2
pins: [definition@0.11.1, design@0.16.6]
refs: [SCR-PRINT-01]
---

E1: Printer list | shipped, space and the member's own profiles | one card per printer with picture, name, and bed size and slots in one line ("250 × 210 × 220 mm · 1 slot"); single choice; the member's own copy of a printer takes the place of its card
E2: Profile details | the selected profile | name, whose profile it is ("Comes with HackCAD", "A profile of the space", "Your own profile"), build volume, nozzle, slots, and where the numbers come from
E3: Clearances table | the selected profile | rows "Tight · press fits" (printer.press), "Normal · sliding fits" (printer.slip), "Running · turning parts" (printer.run), "Loose · print-in-place hinges" (printer.hinge) and "Clearance · drop-in parts" (printer.clear), each with its value, its name and where it comes from: "Prusa MK4 profile", "edited, 20 Dec" or "from Test fit, 3 Dec"
E4: Edit clearances | — | button; turns the values into fields; "Save to my printers" keeps them
E5: Use this printer | — | default button
S1: state no printer yet: the project has none → the list opens with nothing selected and the line "Pick the printer you will use. You can change it later."
S2: state read-only: a shipped or space profile → values are plain text; beside E4 "Saved as your own copy"
S3: state error: a value is empty, not a number or outside 0–2 mm → the field turns red with "Enter a gap between 0 and 2 mm" and Save is disabled
I1: entry: "Printer" in search, or the bed-check message in the status bar (the printer chip of the Print tab comes with SCR-PRINT-01)
I2: double-click a card, or select it and press Enter → uses it and closes
I3: Esc or Cancel → closes with the project's printer unchanged; clearances saved before stay saved
A1: arrow keys move between cards; each card is announced with name, bed size and slots
