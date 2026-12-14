---
id: TC-2
title: Where parts go, and repeatability
verifies: [C4, C6]
---

GoogleTest.
Given a board with a USB connector, a controller, 4 resistors and a decoupling capacitor, all free, then the connector's edge is on the outline, the controller's centre is nearer to the board's centre than any other part's, and the capacitor is within 5 mm of its supply pin.
When it runs twice with seed 3, then the results are equal; seeds 3 and 4 differ.
