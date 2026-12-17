---
id: R-ELEC-045
title: Show as breadboard
status: active
version: 0.2.0
rev: 0
page: REQ.ELEC
slot: reqs
order: 45
source: [F-ELEC-3.C10, F-ELEC-3.AC10, SRC-15#p32, SRC-28#p12]
requires: [R-ELEC-007, R-ELEC-014]
constrained_by: [A-ELEC-2, A-ELEC-1, A-UI-1]
design: [SCR-ELEC-01.E1, SCR-ELEC-01.I1, SCR-ELEC-01.I2]
hash: e3c3cd5b0bb8
pins: [specification@0.10.15]
---

C1: A-ELEC-2 MUST create from the netlist a breadboard layout in which every part sits in an allowed position of R-ELEC-004 and every connection is made by joined holes or flat wires.
C2: A-ELEC-2 MUST use a half breadboard when the parts fit and a full one otherwise, and up to four full ones side by side, joined by flexible wires.
C3: A-ELEC-2 MUST place two-row parts across the channel and give the main supply and ground nets the top rails.
C4: A-ELEC-2 MUST list parts that have no through-hole legs as not shown, with the reason, and place the rest.
C5: A-ELEC-1 MUST keep the result as a normal layout that can be edited, and leave the board it was made from and the netlist unchanged.
C6: A-UI-1 MUST open the existing breadboard layout instead of making another, and offer to draw it again after a confirmation.
V1: A breadboard picture of the milled night light holds 6 parts on a half breadboard with 0 unmade connections.
