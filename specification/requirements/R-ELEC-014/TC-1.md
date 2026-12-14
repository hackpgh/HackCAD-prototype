---
id: TC-1
title: Differences are shown, not fixed
verifies: [C4, C5]
---

GoogleTest.
Given the night light complete on a breadboard and routed on a board, when the connection between LDR1 and U1 A0 is removed from the netlist on the breadboard, then the board's copper is byte-identical to before, and it reports 1 extra connection on that trace and 0 airwires.
When a connection D2 to U1 D3 is added on the board, then the breadboard reports 1 airwire and no wire was added to it.
