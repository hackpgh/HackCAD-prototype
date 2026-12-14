---
id: TC-2
title: Pins that fit
verifies: [C1, C2]
---

GoogleTest.
Given an ESP32 DevKit, when an LED is assigned to GPIO 34, then it is refused as input only, and the pins offered do not include 34, 35, 36 and 39.
When a second part is assigned to GPIO 4 that is in use, then it is refused with the first part's name.
