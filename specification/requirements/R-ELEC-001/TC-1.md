---
id: TC-1
title: Night-light circuit counts
verifies: [C1, C2, C3, C5]
---

GoogleTest.
Given a new project, when a half breadboard and a 70 × 50 mm board are added, then both refer to the same netlist ID and the netlist is empty.
When the night-light parts and nets of this requirement are added, then the netlist has 6 parts, and 6 nets with 2, 2, 2, 2, 3 and 5 pins and a total of 10 connections.
And D1's ratings hold forward voltage 2.0 V and forward current 20 mA from the test library, and its logic voltage is null.
And adding pin S1.1 to net A0 directly, without a joining command, is refused because it is already on net D2.
