---
id: TC-1
title: Night-light export
verifies: [C1, C2, C3, C4]
---

GoogleTest.
Given the night-light circuit fully wired on a half breadboard, when it is exported and parsed, then `format` is "hackcad-circuit", `version` is 1, and there are 6 parts, 6 nets and 1 layout of type "breadboard-half" with 30 columns and 9 wires.
And net "A0" lists "U1.A0", "LDR1.2" and "R2.1", and R2's `forward_voltage` key exists with the value null.
