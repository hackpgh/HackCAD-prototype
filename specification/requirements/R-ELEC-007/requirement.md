---
id: R-ELEC-007
title: Open connections and the next wire
status: active
version: 0.2.0
rev: 0
page: REQ.ELEC
slot: reqs
order: 7
source: [F-ELEC-3.C7, F-ELEC-3.AC5, SRC-15#p33, SRC-21#p7]
requires: [R-ELEC-006]
constrained_by: [A-ELEC-1, A-REND-1, A-UI-1]
design: [SCR-ELEC-01.E8, SCR-ELEC-01.E11, SCR-ELEC-01.E14, SCR-ELEC-01.S3, SCR-ELEC-01.I4]
hash: 41fa54f74a47
pins: [specification@0.10.15]
---

C1: A-ELEC-1 MUST count the unmade connections of a layout, per net, as the number of separate joined groups that hold the net's placed pins or a rail given to that net, minus one, and never below 0.
C2: A-ELEC-1 MUST report one airwire per unmade connection, chosen so that the total length over each net is the shortest that joins its groups.
C3: A-ELEC-1 MUST list unmade connections in the order of the nets in the netlist and, within a net, shortest first.
C4: A-UI-1 MUST mark the first connection in that list as the next one while the Wire tool is on, light up both of its joined groups in blue with a dashed line between them, and go to the following one after each wire.
C5: A-UI-1 MUST skip to the following connection when Tab is pressed and start again from the first after the last.
C6: A-UI-1 MUST tick a connection in the Wires panel when it is made, and show the count of unmade connections in the status block and the panel heading.
C7: A-ELEC-1 MUST update the count and the airwires within 50 ms of a change on a layout with 30 parts.
V1: The night light has 9 unmade connections once its parts are placed, and 0 after nine wires.
