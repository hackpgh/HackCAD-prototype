---
id: TC-1
title: Nano across the channel
verifies: [C1, C2, C3]
---

GoogleTest.
Given an empty half breadboard and an Arduino Nano (2 × 15 pins, rows 15.24 mm apart), when it is placed with its rows in d and h at columns 1 to 15, then all 30 pins report good holes and the placement succeeds.
When it is tried at column 17, then pins past column 30 make the reason `off_board`.
When a second Nano is tried at columns 10 to 24 in the same rows, then the reason is `hole_used` for 12 pins.
When a 14-pin chip with rows 7.62 mm apart is tried with both rows between a and e, then the reason is `not_straddling`; every refused try leaves the layout byte-identical.
When a JST PH socket is tried, whose pins are 2 mm apart, then the reason is `off_grid`.
