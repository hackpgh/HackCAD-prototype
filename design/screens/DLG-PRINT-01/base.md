---
id: DLG-PRINT-01
title: Printer picker and printer profile
status: active
version: 0.1.0
rev: 0
maturity: draft
area: PRINT
serves: [F-PRT-1]
satisfies: [F-PRT-1.AC1, F-PRT-1.AC2, F-PRT-1.AC4, F-PRT-1.AC5]
source: [SRC-24#p22, SRC-27#p23, SRC-18#p5]
hash: 94f7f4328b48
pins: [definition@0.2.0]
---

E1: Printer list | shipped and space profiles | one card per printer with picture, name, bed size ("250 × 210 × 220 mm") and slots ("1 slot", "4 slots"); single choice
E2: Profile details | the selected profile | build volume, nozzle, slots, and where each number comes from
E3: Clearances table | the selected profile | rows "Tight · press fits", "Normal · sliding fits", "Loose · print-in-place hinges" and "Clearance · drop-in parts", each with its value, its name (printer.press …) and "from Test fit, 3 Dec" when measured
E4: Edit clearances | — | button; turns the values into fields; "Save to my printers" keeps them
E5: Use this printer | — | default button
S1: state no printer yet: the project has none → the list opens with nothing selected and the line "Pick the printer you will use. You can change it later."
S2: state read-only: a shipped or space profile → values are plain text; E4 explains "Saved as your own copy"
S3: state error: a value is empty, not a number or outside 0–2 mm → the field turns red with "Enter a gap between 0 and 2 mm" and Save is disabled
I1: entry: click the printer chip on the Print tab, "Printer" in search, or the bed-check message in the status bar
I2: double-click a card, or select it and press Enter → uses it and closes
I3: Esc or Cancel → closes with the project's printer unchanged
A1: arrow keys move between cards; each card is announced with name, bed size and slots
<!-- file: prose.md -->
Where a member says which printer they will use, and where the numbers behind fits live. Clearances are edited here and nowhere else, because they describe the machine and not the project.
