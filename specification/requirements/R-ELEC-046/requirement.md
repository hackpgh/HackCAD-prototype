---
id: R-ELEC-046
title: Schematic layout, tidying and symbol styles
status: active
version: pending
rev: 2
page: REQ.ELEC
slot: reqs
order: 46
source: [F-ELEC-3.C11, F-ELEC-3.AC11, SRC-15#p31, SRC-21#p8, SRC-28#p15]
requires: [R-ELEC-015]
constrained_by: [A-ELEC-1, A-LIB-1, A-UI-1]
design: [SCR-ELEC-03.E3, SCR-ELEC-03.E4, SCR-ELEC-03.E5, SCR-ELEC-03.I2, SCR-ELEC-03.I3, SCR-ELEC-03.A1]
hash: 5a55a047bfbe
pins: [specification@0.21.4]
refs: [A-ELEC-1, A-LIB-1]
---

C1: A-ELEC-1 MUST lay out a new schematic with supply symbols above the parts they feed, ground symbols below, the controller in the middle, and parts that drive it on its left and parts that it drives on its right.
C2: A-ELEC-1 MUST group the controller's pins in its symbol by function: power, ground, analog, digital and bus pins, and the rest under "Other".
C3: A-ELEC-1 MUST replace a line by a net label at each end when it would cross more than 3 other lines or be longer than both half the drawing's width and 30 steps of its grid.
C4: A-ELEC-1 MUST let a symbol be moved on a 2.54 mm grid, and turned, with its lines following, as one undoable command that does not touch the netlist, and refuse a place where its area and that of another symbol would be less than 3 steps apart, with the name of that symbol; a box is not turned.
C5: A-ELEC-1 MUST keep the position of every symbol in the project once one was moved or Tidy layout was used, unaffected by changes on a board or breadboard, and place a part that is added later without moving the others.
C6: A-LIB-1 MUST give every electronic part an IEC symbol beside its ANSI symbol, and A-ELEC-1 keeps the chosen style per project, ANSI to start.
C7: A-ELEC-1 MUST lay out every symbol again on Tidy layout, after a confirmation, as one undo step.
C8: A-ELEC-1 MUST put the parts after the 500th of a circuit in rows, with net labels in place of lines, and refuse to move any symbol of such a circuit with a sentence that says why.
V1: Moving R1 on the board leaves the schematic file section byte-identical; switching to IEC changes R1 from a zigzag to a box.
