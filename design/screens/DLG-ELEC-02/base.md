---
id: DLG-ELEC-02
title: Promote
status: active
version: 0.1.0
rev: 0
area: ELEC
source: [SRC-21#p9, SRC-28#p12, SRC-16#p31]
serves: [F-ELEC-4]
satisfies: [F-ELEC-4.AC1, F-ELEC-4.AC2]
maturity: draft
hash: 8d434ce9d010
pins: [definition@0.2.0]
---

E1: Board size | "Fit to parts" and the stock blanks (70 × 50 mm, 100 × 70 mm, and the space's own) | Fit to parts is the default
E2: Copper sides | "Single-sided", "Double-sided" | Single-sided is the default
E3: Machine and bit | the project's CNC and its isolation bits | below it, the resulting rules: "Traces 0.6 mm, gaps 0.4 mm"
E4: Parts side | "Bare side (solder on the copper side)", "Copper side" | the bare side is the default on a single-sided board
E5: Priority | "Fewest jumpers", "Smallest board" | Fewest jumpers is the default
E6: Rail names | one row per rail in use without a name | "5V", "3V3", "GND" or a typed name; shown only when a rail has no name
E7: Promote | — | creates the board and opens it; disabled while a field is not valid
E8: Perfboard size | columns × rows | replaces E1 to E5 when Perfboard was chosen; "Fit to parts" is the default
S1: state does not fit: the parts cannot fit the blank → "These parts need at least 62 × 41 mm. Pick a larger blank." under E1
S2: state unplaced parts: some netlist parts are not on the breadboard → "2 parts are not on the breadboard: C1, C2. They will be added beside the others."
S3: state unmade connections: the breadboard is not finished → "3 connections are not wired yet. The board will include them."
I1: entry: Promote ▸ Milled board or Promote ▸ Perfboard in SCR-ELEC-01
I2: exit: the new board opens in SCR-ELEC-02 (or SCR-ELEC-01 for a perfboard) with its chip (CNC) in the tree; when auto layout is available, its result card follows
I3: Esc or Cancel closes the dialog and changes nothing
A1: focus starts on Board size; Enter promotes when the dialog is valid
<!-- file: prose.md -->
One dialog asks the few things HackCAD needs to turn a breadboard into a board. The defaults suit a small single-sided board milled in the space.
