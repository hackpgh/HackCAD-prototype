---
id: R-ELEC-045
title: Show as breadboard
status: active
version: pending
rev: 1
page: REQ.ELEC
slot: reqs
order: 45
source: [F-ELEC-3.C10, F-ELEC-3.AC10, SRC-15#p32, SRC-28#p12]
requires: [R-ELEC-007, R-ELEC-014]
constrained_by: [A-ELEC-2, A-ELEC-1, A-UI-1]
design: [SCR-ELEC-01.E1, SCR-ELEC-01.I1, SCR-ELEC-01.I2]
hash: 5734ef98bf34
pins: [specification@0.21.4]
refs: [A-ELEC-1, A-ELEC-2, A-UI-1, R-ELEC-004]
---

C1: A-ELEC-2 MUST create from the netlist a breadboard layout in which every part sits in an allowed position of R-ELEC-004 and every connection is made by joined holes, flat wires or, where no flat wire finds a way, flexible wires, and check the finished layout against the netlist before keeping it.
C2: A-ELEC-2 MUST use a half breadboard when the parts and their wires fit and a full one otherwise, and up to four full ones in one layout, drawn one below the other and joined by flexible wires.
C3: A-ELEC-2 MUST place two-row parts across the channel and give the main supply net the top + rail and the main ground net the top − rail of the first board.
C4: A-ELEC-2 MUST list as not shown, each with the reason, the parts that have no through-hole legs, whose legs do not match the holes, that are so wide or whose rows are so close that they cannot be wired, or that find no room on four full breadboards, and place the rest.
C5: A-ELEC-1 MUST keep the result as a normal layout that can be edited, and leave the board it was made from and the netlist unchanged.
C6: A-UI-1 MUST open the existing breadboard layout instead of making another, and offer to draw it again after a confirmation.
V1: A breadboard picture of the milled night light holds 6 parts on a half breadboard with 0 unmade connections.
