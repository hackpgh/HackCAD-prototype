---
id: R-ELEC-017
title: Promote a breadboard
status: active
version: 0.2.0
rev: 0
page: REQ.ELEC
slot: reqs
order: 17
source: [F-ELEC-4.C1, F-ELEC-4.C2, F-ELEC-4.C3, F-ELEC-4.AC1, F-ELEC-4.AC2, SRC-21#p9, SRC-28#p12]
requires: [R-ELEC-007, R-ELEC-009, R-ELEC-014]
constrained_by: [A-ELEC-1, A-PROF-1, A-UI-1]
design: [SCR-ELEC-01.E10, DLG-ELEC-02.E1, DLG-ELEC-02.E2, DLG-ELEC-02.E3, DLG-ELEC-02.E4, DLG-ELEC-02.E5, DLG-ELEC-02.E6, DLG-ELEC-02.E7, DLG-ELEC-02.E8, DLG-ELEC-02.S1, DLG-ELEC-02.S2, DLG-ELEC-02.S3, DLG-ELEC-02.I1, DLG-ELEC-02.I2, DLG-ELEC-02.I3]
hash: eb9b51c8200d
pins: [specification@0.10.28]
---

C1: A-ELEC-1 MUST create from a breadboard a new milled-board or perfboard layout over the same netlist, leaving the breadboard unchanged, as one command.
C2: A-ELEC-1 MUST read every joined group and wire of the breadboard as connections and add those missing from the netlist before it promotes.
C3: A-ELEC-1 MUST turn each rail in use into a named net: GND when it holds a ground pin, the supply pin's voltage ("5V", "3V3") when it holds one supply pin, and otherwise the name the member gives in the dialog.
C4: A-UI-1 MUST ask for board size, copper sides, machine and bit, parts side and priority in one dialog, starting with Fit to parts, Single-sided, the project's CNC and its isolation bit, Bare side and Fewest jumpers.
C5: A-PROF-1 MUST supply the stock blanks, at least 70 × 50 mm and 100 × 70 mm.
C6: A-ELEC-1 MUST place the parts in the arrangement they had on the breadboard, centred on the board and with one scale per axis of at most 1, the largest at which every part outline stays 2 mm inside the board edge.
C7: A-ELEC-1 MUST put parts that are not on the breadboard in a free place beside the others, and list them.
C8: A-ELEC-1 MUST refuse a blank on which a part or the total of the part outlines cannot fit, with the smallest size that holds the arrangement.
C9: A-ELEC-1 MUST start every connection of the new board as an airwire, and a controller in sockets with its socket footprint (1.0 mm drills).
C10: A-ELEC-1 MUST place the parts of a promoted perfboard on its holes in their breadboard arrangement, with every connection unmade.
V1: The night light on a 70 × 50 mm blank has the same 6 parts and left-to-right order as the breadboard, 10 airwires, and nets 5V and GND.
