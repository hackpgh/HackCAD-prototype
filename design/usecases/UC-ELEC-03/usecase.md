---
id: UC-ELEC-03
title: Plan and test a circuit on a breadboard
status: active
version: 0.1.0
rev: 0
area: ELEC
source: [SRC-21#p3, SRC-21#p4, SRC-21#p5, SRC-21#p6, SRC-21#p7, SRC-28#p10, SRC-28#p11, SRC-28#p18]
persona: all
serves: [F-ELEC-3]
realizes: [F-ELEC-3.UC-1, F-ELEC-3.UC-3, F-ELEC-3.UC-4]
satisfies: [F-ELEC-3.AC1, F-ELEC-3.AC2, F-ELEC-3.AC3, F-ELEC-3.AC4, F-ELEC-3.AC5, F-ELEC-3.AC8, F-ELEC-3.AC9, F-ELEC-3.AC13]
screens: [DLG-ELEC-01, SCR-ELEC-01]
flow: FL-ELEC-02
maturity: draft
hash: 1aa74fe81bf2
pins: [definition@0.11.2, design@0.16.15]
---

G1: Plan the circuit so that it works when it is built exactly as drawn.
P1: An Electronics project is open.
T1: The member clicks Board and chooses Proto board ▸ Half breadboard ▸ Add board.
S1: The member drags an Arduino Nano across the centre channel; the 30 holes glow green.
S2: The member lays R1 across columns 18 to 22, types 220 Ω, and places the LED, the button, the sensor and R2.
S3: The member points at a hole to see what it is joined to.
S4: The member pastes the circuit's pin list, or starts wiring; the Wires panel lists what is still to make.
S5: The member presses W; the next connection's two strips light up, and the member clicks a free hole in each.
S6: The member repeats S5 until the status block reads "0 unmade".
X1: S2 — both leads of R1 are in one column → the ghost turns red with the reason and cannot be dropped.
X2: S5 — the member wants to do another connection first → Tab skips to the next.
X3: S5 — the wire would join two named nets → it is not added, and the hint bar says which nets.
X4: T1 — the circuit is to be soldered → the member adds a Perfboard or Stripboard; the parts are in Parts to place, and bridges or cuts are made on the underside.
X5: S6 — the member wants to simulate first → Export circuit saves the file for HackBench.
O1: The breadboard layout has every part and connection, and the netlist holds the circuit.
