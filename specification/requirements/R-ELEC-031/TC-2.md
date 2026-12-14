---
id: TC-2
title: Rows and the netlist
verifies: [C1, C2]
---

GoogleTest.
Given an ESP32 and a relay module, when pin GPIO 5 and pin IN are picked, then there is one row and the netlist has one more connection; a deleted row takes both away.
Given a connection that is made by a trace on a board, then it is not in the wiring list.
