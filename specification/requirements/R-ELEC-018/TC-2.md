---
id: TC-2
title: Limits, resistor and other views
verifies: [C4, C6, C8, C11]
---

GoogleTest.
Given a fixture where a 2.5 in wide area without room for a pad separates two pads, when a jumper is asked for, then it is refused and the board is unchanged.
Given J1 of 0.3 in and a 0 Ω resistor with a span of 0.2 to 1.2 in, when the swap is made, then J1 is gone from the jumper list, the resistor is in the BOM and the connection is still made; with a length of 0.1 in the swap is refused.
And the schematic and breadboard of the night light are the same before and after the jumper, and its 3D board has 7 component bodies, with J1's wire 1 mm above the parts side.
