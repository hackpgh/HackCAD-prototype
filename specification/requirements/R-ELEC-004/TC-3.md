---
id: TC-3
title: What the member sees (S9 steps 2 and 3)
verifies: [C6, C7, C8]
---

Qt Test.
Given the breadboard view, when a Nano is dragged to columns 1 to 15, then the hovered state lists 30 good holes, the marks update within 50 ms of the pointer event, and after the drop the panel reads "All 30 legs land in free holes". For a part with two legs it reads "Both legs land in free holes".
When R1 is dragged upright over column 18, then the ghost state is "not allowed" and the pointer text is "Both leads of R1 are in column 18, so it does nothing."; releasing the mouse adds nothing.
When R1 is dropped across columns 18 to 22 and "220 Ω" is typed, then the panel shows 220 Ω, "R1 · 4 holes" and holes a18 and a22.
