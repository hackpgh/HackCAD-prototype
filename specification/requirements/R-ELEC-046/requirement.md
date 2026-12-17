---
id: R-ELEC-046
title: Schematic layout, tidying and symbol styles
status: active
version: 0.2.0
rev: 0
page: REQ.ELEC
slot: reqs
order: 46
source: [F-ELEC-3.C11, F-ELEC-3.AC11, SRC-15#p31, SRC-21#p8, SRC-28#p15]
requires: [R-ELEC-015]
constrained_by: [A-ELEC-1, A-LIB-1, A-UI-1]
design: [SCR-ELEC-03.E3, SCR-ELEC-03.E4, SCR-ELEC-03.E5, SCR-ELEC-03.I2, SCR-ELEC-03.I3, SCR-ELEC-03.A1]
hash: 4adb257a8828
pins: [specification@0.10.28]
---

C1: A-ELEC-1 MUST lay out a new schematic with supply symbols above the parts they feed, ground symbols below, the controller in the middle, and parts that drive it on its left and parts that it drives on its right.
C2: A-ELEC-1 MUST group the controller's pins in its symbol by function: power, ground, analog, digital and bus pins.
C3: A-ELEC-1 MUST replace a line by a net label at each end when it would cross more than 3 other lines or be longer than half the drawing's width.
C4: A-ELEC-1 MUST let a symbol be moved on a 2.54 mm grid, and turned, with its lines following, as one undoable command that does not touch the netlist.
C5: A-ELEC-1 MUST keep the position of every symbol in the project, unaffected by changes on a board or breadboard.
C6: A-LIB-1 MUST give every electronic part an IEC symbol beside its ANSI symbol, and A-ELEC-1 keeps the chosen style per project, ANSI to start.
C7: A-ELEC-1 MUST lay out every symbol again on Tidy layout, after a confirmation, as one undo step.
V1: Moving R1 on the board leaves the schematic file section byte-identical; switching to IEC changes R1 from a zigzag to a box.
