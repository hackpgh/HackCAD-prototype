---
id: TC-7
title: A spindle switched by hand
verifies: [C11]
---

**Runner.** GoogleTest (core)

**Given** the shipped Shapeoko profile and a job with two bits.

**When** it is posted.

**Then** the file starts with an M0 that says to switch the spindle on and ends with one that says to switch it off; before the change there is an M0 with "switch the spindle off", and after it one with "switch the spindle on" and the speed, both at the safe height.
