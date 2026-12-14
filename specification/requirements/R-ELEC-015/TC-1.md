---
id: TC-1
title: The drawing says what the netlist says
verifies: [C1, C2, C3, C4, C5]
---

GoogleTest.
Given the night-light circuit, when the schematic is generated, then it has 6 symbols with labels "R1 220 Ω", "R2 10 kΩ", "D1", "S1", "LDR1" and "U1", no two symbol boxes overlap, and no line crosses a symbol box.
And following its lines, dots and labels gives the same 6 nets with the same pins as the netlist.
And two crossing lines of different nets have no dot.
And a test part without a symbol is drawn as a box with its pin names.
