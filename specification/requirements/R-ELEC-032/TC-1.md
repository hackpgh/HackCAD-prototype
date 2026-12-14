---
id: TC-1
title: Two presets
verifies: [C3, C4, C5]
---

GoogleTest.
Given an ESP32 DevKit, two TMC2209 drivers and two NEMA motors, when the 2-axis preset is applied, then each driver has step, direction, enable, power and ground connected, each motor has 4 connections to its own driver, and one undo removes them all; a relay that was wired before is unchanged.
Given only one driver, then the result names one missing stepper driver and nothing has changed.
