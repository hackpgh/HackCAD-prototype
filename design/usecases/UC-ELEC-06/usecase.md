---
id: UC-ELEC-06
title: Wire modules and configure the machine
status: active
version: 0.1.0
rev: 0
area: ELEC
source: [SRC-19#p9, SRC-19#p21, SRC-23#p12, SRC-24#p21, SRC-27#p20, SRC-27#p24]
persona: all
serves: [F-ELEC-6, F-ELEC-7]
realizes: [F-ELEC-6.UC-1, F-ELEC-6.UC-2, F-ELEC-6.UC-3, F-ELEC-7.UC-1, F-ELEC-7.UC-2]
satisfies: [F-ELEC-6.AC1, F-ELEC-6.AC2, F-ELEC-6.AC3, F-ELEC-6.AC4, F-ELEC-6.AC5, F-ELEC-6.AC6, F-ELEC-6.AC7, F-ELEC-7.AC1, F-ELEC-7.AC2, F-ELEC-7.AC3, F-ELEC-7.AC4]
screens: [SCR-ELEC-06, SCR-ELEC-07, SCR-ELEC-09, DLG-ELEC-05]
flow: FL-ELEC-04
maturity: draft
hash: fa8592ed1b3a
pins: [definition@0.3.0, design@0.4.8]
---

G1: Know every wire of the machine, and give the firmware the same pins and numbers.
P1: The modules and motors are placed in the project.
T1: The member clicks Wiring.
S1: The member chooses Preset ▸ 2-axis stepper controller; motors, drivers and controller are wired.
S2: The member clicks the limit switch and then the controller pin it uses.
S3: HackCAD asks how the pan motor's cable travels; the member chooses Cable chain.
S4: The member checks the pins in SCR-ELEC-07 and changes one.
S5: The member clicks Design check and reads SCR-ELEC-09.
S6: The member clicks Export config, chooses FluidNC and saves the file.
X1: S1 — a part the preset needs is missing → the panel says which and offers to add it.
X2: S2 — there are many connections → the member pastes a pin list; lines with problems are listed.
X3: S4 — an analog part has no analog pin → an ADC is added and connected over I²C.
X4: S5 — the E-stop only goes to a controller pin → an error tells the member to wire it through a relay.
X5: S5 — a battery pocket is not confirmed → the checklist stays amber until its three points are ticked.
X6: S6 — the project is Arduino code rather than a machine → Export as Arduino header in SCR-ELEC-07.
O1: The wiring list has a length for each wire and the BOM includes 10% spare; the exported file matches the model.
