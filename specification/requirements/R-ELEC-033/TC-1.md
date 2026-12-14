---
id: TC-1
title: Reading lines
verifies: [C1, C2, C3]
---

GoogleTest.
Given parts U1, R1 and D1, when "U1 D9 -> R1 1", "u1.gnd1, d1 cathode : GND", "# note", "" and "U1 D99 -> R1 2" are read, then there are two connections, the second on net GND, and line 5 is returned with "U1 has no pin D99".
Given a project with one ESP32, when "ESP23 4 to R1 1" is read, then the reason suggests ESP32.
