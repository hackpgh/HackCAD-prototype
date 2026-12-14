---
id: TC-3
title: Emulator controls and the ADC (S6 step 6)
verifies: [C6, C7]
---

Qt Test.
Given a board with a Raspberry Pi Zero 2 W, D-pad, ABXY, Start, Select and stick, when Pin map ▸ Preset ▸ Emulator controls is chosen, then all 10 switches have a pin, an ADC module is in the tree connected over I²C, the stick's two axes go to it, the note says so, and the status bar shows the number of connections to route.
When one button's pin is changed to a free one, then the change is kept and the count is the same.
