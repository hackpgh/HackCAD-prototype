---
id: TC-1
title: Counting the night light
verifies: [C1, C2, C3]
---

GoogleTest.
Given the night light's parts placed as in the tutorial (Nano columns 1 to 15, R1 18–22, D1 22–25, S1 27–29, LDR1 19–21, R2 from 19 to the top − rail) with top rails 5V and GND and no wires, then the unmade count is 9: 2 on 5V, 1 on D2, 1 on D9, 0 on LED_A, 1 on A0 and 4 on GND.
And there are 9 airwires, the first two on 5V and the third on D2.
When a part of net D2 is not placed, then D2 counts 0.
