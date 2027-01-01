---
id: DLG-ELEC-02
title: Promote
status: active
version: pending
rev: 2
area: ELEC
source: [SRC-21#p9, SRC-28#p12, SRC-16#p31]
serves: [F-ELEC-4]
satisfies: [F-ELEC-4.AC1, F-ELEC-4.AC2]
maturity: draft
hash: 439471d54712
pins: [definition@0.12.4]
refs: [SCR-ELEC-01, SCR-ELEC-02]
---

E1: Board size | "Fit to parts" and the stock blanks (70 × 50 mm, 100 × 70 mm, and the space's own) | Fit to parts is the default; the blanks are sorted by size
E2: Copper sides | "Single-sided", "Double-sided" | Single-sided is the default
E3: Machine and bit | the CNCs of the space and its V-bits with a known tip width | the machine that is marked for circuit boards is the default, and the finest bit, or a 30° V-bit with a tip of 0.1 mm when the space has none; below it, the resulting rules: "Traces 0.6 mm, gaps 0.4 mm", and a warning when the board is larger than the travel of the machine
E4: Parts side | "Bare side (solder on the copper side)", "Copper side" | the bare side is the default; not shown for a double-sided board
E5: Priority | "Fewest jumpers", "Smallest board" | Fewest jumpers is the default; Smallest board counts only with Fit to parts
E6: Rail names | one row per rail in use whose net is not clear | "5V", "3V3", "GND" or a typed name; shown only when there is such a rail, with what is on it; a row stays after it was named
E7: Promote | — | creates the board and opens it; disabled while a field is not valid; a refusal is shown in the dialog, which stays open
E8: Perfboard size | "Fit to parts" or "Columns × rows" with two numbers | replaces E1 to E5 when Perfboard was chosen; Fit to parts is the default
S1: state does not fit: the parts cannot fit the blank → "These parts need at least 62 × 41 mm. Pick a larger blank." under E1; for a perfboard in holes, under E8
S2: state unplaced parts: some netlist parts are not on the breadboard → "2 parts are not on the breadboard: C1, C2. They will be added beside the others."; parts that no board takes are named in a line of their own
S3: state unmade connections: the breadboard is not finished → "3 connections are not wired yet. The board will include them."
I1: entry: Promote ▸ Milled board or Promote ▸ Perfboard in SCR-ELEC-01
I2: exit: the new board opens in SCR-ELEC-02 (or SCR-ELEC-01 for a perfboard) with its chip (CNC) in the tree; its result card follows with auto layout (#131)
I3: Esc or Cancel closes the dialog and changes nothing
A1: focus starts on Board size; Enter promotes when the dialog is valid
