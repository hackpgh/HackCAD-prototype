---
id: TC-1
title: Night light and a larger circuit
verifies: [C1, C2, C3, C5]
---

GoogleTest.
Given the milled night light in a project without a breadboard, when it is shown as a breadboard, then a half breadboard holds 6 parts, all in allowed positions, with 0 unmade and 0 extra connections, the Nano straddles the channel, the top rails carry 5V and GND, and the board and netlist are byte-identical to before.
Given a circuit with two Nanos and 12 resistors, then a full breadboard or more is used with 0 unmade connections.
Given circuits at random, when each is shown as a breadboard, then a walk over holes, rails, legs and wires that shares no code with HackCAD finds the nets of the netlist and no others, also when the rails of full boards are parted after hole 25.
