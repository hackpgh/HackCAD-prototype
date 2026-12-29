---
id: TC-2
title: Tooltip (S9 step 4)
verifies: [C3, C4, C5]
---

Qt Test.
Given the same breadboard, when the pointer is over g19, then five holes are lit and the tooltip is "Column 19, rows f–j: LDR1 leg, R2 leg · A0".
When the pointer leaves the board, then no hole is lit.
When the hole cursor is moved to g19 with the arrow keys, then the accessible text is the same string.
Given a full breadboard, when the pointer moves over its holes, then each move takes at most 16 ms.
Given the picture without colour, then the lit holes still differ from the others.
