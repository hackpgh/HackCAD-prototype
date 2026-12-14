---
id: TC-1
title: The motor is deleted
verifies: [C1, C2]
---

Framework: Qt Test.

**Given** a defined sketch with four circles projected from a motor, and an outline dimensioned from them.

**When** the motor is deleted and the sketch is opened.

**Then** the circles are in place with the style `source lost`, the state is `defined`, and the hint bar reads "4 projected edges lost their source".
