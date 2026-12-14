---
id: TC-2
title: Bridges and cuts
verifies: [C6, C7]
---

GoogleTest.
Given a 24 × 18 perfboard, when the bridge between pads (3,3) and (4,3) is switched on, then they are one group, and switched again they are two; a bridge between (3,3) and (5,3) or (4,4) is refused.
Given a stripboard, when hole 10 of strip 3 is cut, then holes 1 to 9 and 11 to 24 are two groups; cutting a hole that holds a lead is refused.
When a bridge is tried on a breadboard, then it is refused.
