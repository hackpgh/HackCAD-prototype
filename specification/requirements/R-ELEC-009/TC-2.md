---
id: TC-2
title: Changing and typing rules
verifies: [C4, C5, C6, C8]
---

GoogleTest.
Given a board without a bit, then the rules are 0.6 and 0.4 mm and marked as not checked.
Given a board with 0.6 mm traces and the 30° bit, when the bit is changed to the 60° one, then the design check lists every trace as too narrow, and their width is still 0.6 mm.
When the clearance is set to 0.5 mm with the 30° bit, then it is accepted; when it is set to 0.3 mm, then the result is `below_bit_minimum` with 0.40.
When the board has the clearance 0.5 mm and the bit is changed to the 60° one, then the clearance is 0.75 mm.
When the project is saved and opened, then the board has the same bit.
