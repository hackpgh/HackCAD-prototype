---
id: TC-1
title: Night light to a 70 × 50 mm board (S9 step 7)
verifies: [C1, C2, C6, C9]
---

GoogleTest.
Given the wired night light, when it is promoted to 70 × 50 mm single-sided, then the project has one more layout of type milled, the breadboard is byte-identical, the board has 6 parts whose outlines are at least 2 mm inside the edge, their left-to-right order equals the breadboard's, and there are 10 airwires and no traces.
And U1's 30 holes are 1.0 mm.
Given a breadboard with a wire whose connection was missing from the netlist, then the netlist has it after promoting.
