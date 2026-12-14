---
id: TC-1
title: Layout of the night light
verifies: [C1, C2, C3]
---

GoogleTest.
Given the night-light circuit, when the schematic is laid out anew, then every 5V symbol is above and every GND symbol below the part it is joined to, U1's centre is within the middle third, the button and the sensor are left of U1, and R1 and D1 are right of it.
And U1's symbol lists 5V under power, GND twice under ground, A0 under analog, and D2 and D9 under digital.
Given a circuit with a bus of 8 lines across the drawing, then none of its lines crosses more than 3 others.
