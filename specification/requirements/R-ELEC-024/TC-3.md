---
id: TC-3
title: The slider's plate (S2 step 18)
verifies: [C1, C2]
---

Qt Test.
Given a project with the Electronics tool set, when an ESP32 DevKit, two TMC2209 drivers and a buck converter are dragged in and Mounting plate is clicked, then the dialog shows 4 modules and the standoff count equals the sum of their holes (16 with the built-in library), and after OK the tree shows Mounting plate with the print chip.
