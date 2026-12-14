---
id: TC-1
title: Wires and the netlist
verifies: [C1, C2, C3, C4, C8]
---

GoogleTest.
Given a half breadboard with the night-light parts and an empty netlist, when a flat wire is added from b7 to e18 with a bend at b18, then its length is 1.4 in and U1's pin in column 7 and R1.1 are on one net.
When a second wire is added between the same two columns, then the result is `already_joined`.
Given rails named 5V and GND, when a wire is added between them, then the result is `net_name_conflict` and the layout is unchanged.
When the first wire is deleted, then the net still holds both pins and the layout has 1 more unmade connection; when Remove connection is run, then the pins are on no common net.
