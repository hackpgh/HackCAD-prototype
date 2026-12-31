---
id: TC-3
title: The slider's plate (S2 step 18)
verifies: [C1, C2]
---

Qt Test.
Given a project with the Electronics tool set, when an ESP32 DevKit, two TMC2209 drivers and a buck converter are dragged in and Mounting plate is clicked, then the dialog shows 4 modules and the standoff count equals the sum of their holes, with four corner supports for each module that has none (14 with the built-in library: 4 for each of three boards without holes and 2 for the buck converter), and after OK the tree shows Mounting plate with the print chip.
