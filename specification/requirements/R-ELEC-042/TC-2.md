---
id: TC-2
title: Buttons
verifies: [C3, C4]
---

Qt Test.
Given that result, when the pointer is on Make jumper, then a ghost jumper is shown and the board is unchanged; when it is clicked, then the card reads "Routed 10 of 10 connections · 1 jumper" and one undo brings back 9 of 10.
When Try again is clicked, then at least one part has another position, and one undo restores it.
