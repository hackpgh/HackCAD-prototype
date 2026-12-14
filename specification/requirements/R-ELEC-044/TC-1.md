---
id: TC-1
title: Overlap and fixes
verifies: [C1, C4, C5, C6]
---

GoogleTest.
Given the stored night light (S9 step 8), when S1 is moved next to LDR1, then there is one overlap between GND and A0 that names S1.
When the part is moved back, then the board is byte-identical to the stored one.
When the two traces are routed again on a board with room around them, then there is no overlap; on a board without room that fix is marked "No other path".
When a jumper is made, then there is no overlap and one more jumper.
Given two traces of net GND that cross, then there is no overlap.
