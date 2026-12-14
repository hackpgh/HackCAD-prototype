---
id: TC-2
title: Next connection with Tab (S9 step 5)
verifies: [C4, C5, C6]
---

Qt Test.
Given that layout, when W is pressed and two wires are made in the lit strips, then the next connection is D2 to S1, the Wires panel shows 2 ticks, and the status block reads "7 unmade".
When Tab is pressed, then the next connection is on D9; when it is pressed 6 more times, then it is D2 again.
When the remaining 7 wires are made, then the status block reads "0 unmade", the panel reads "Every connection is made." and the tree shows Wires × 9.
