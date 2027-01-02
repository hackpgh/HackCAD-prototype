---
id: TC-2
title: Positions last
verifies: [C4, C5, C7, C8]
---

GoogleTest.
Given the schematic with R1 moved by 25.4 mm and turned, when R1 is moved on the board and the project is saved and opened, then the schematic's positions are the same and the netlist is unchanged.
When Tidy layout is run and undone, then R1 is where it was moved to.
When R1 is moved onto U1, then it is refused and U1 is named.
Given a circuit of more than 500 parts, when one is moved, then it is refused with the reason.
