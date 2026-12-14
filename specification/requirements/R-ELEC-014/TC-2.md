---
id: TC-2
title: Switch and highlight (S9 step 6)
verifies: [C1, C2, C3, C6, C7]
---

Qt Test.
Given the wired night light, when Schematic is clicked and R1 is clicked, then R1 is selected in the tree; when Breadboard is clicked, then R1 is highlighted there.
When Split shows Schematic and Breadboard and net GND is clicked in one, then every part of GND is highlighted in both.
Given the extra connection of TC-1, then the Board view shows the label "Extra connection" at that trace.
Given a project with only a breadboard, when Board is clicked, then the view offers Add board.
