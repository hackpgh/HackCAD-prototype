---
id: TC-4
title: Add a half breadboard (S9 step 1)
verifies: [C8]
---

Qt Test.
Given a new Electronics project, when Board, Proto board, Half breadboard and Add board are clicked, then the Breadboard view opens with 30 columns and the tree shows Netlist and Breadboard layout.
Given the dialog with Perfboard chosen, then Columns reads 24 and Rows 18; when Columns is set to 101, then Add board is disabled and the field shows "Use 1 to 100 holes."
