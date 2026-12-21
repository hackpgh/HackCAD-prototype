---
id: UC-ELEC-05
title: Check the circuit in another view
status: active
version: 0.1.0
rev: 0
area: ELEC
source: [SRC-21#p8, SRC-28#p12, SRC-28#p15]
persona: all
serves: [F-ELEC-3]
realizes: [F-ELEC-3.UC-2]
satisfies: [F-ELEC-3.AC6, F-ELEC-3.AC7, F-ELEC-3.AC10, F-ELEC-3.AC11, F-ELEC-3.AC12]
screens: [SCR-ELEC-01, SCR-ELEC-02, SCR-ELEC-03]
maturity: draft
hash: 178b4aec8cd3
pins: [definition@0.3.0, design@0.4.8]
---

G1: See the same circuit as a schematic, a breadboard or a board.
P1: The netlist has parts.
T1: The member clicks another view in the switcher.
S1: The member clicks Schematic; SCR-ELEC-03 shows the circuit with ANSI symbols.
S2: The member selects R1; it lights up here, on the breadboard and in the tree.
S3: The member drags a symbol to tidy the drawing.
S4: The member clicks Split to see the schematic beside the board.
X1: S1 — the project has no breadboard → Show as breadboard draws one from the netlist; it is kept and can be tidied.
X2: S2 — a view lacks a connection or has one too many → a dashed line or an "Extra connection" marker shows it.
X3: S3 — the member tries to change a connection → the hint bar says that the schematic is read-only.
O1: Nothing in the circuit has changed; symbol positions and the breadboard picture are kept in the project.
<!-- file: prose.md -->
Members who cannot read a schematic can always go back to a breadboard picture, and members who prefer schematics never have to draw one.
