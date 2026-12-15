---
id: TC-4
title: The face returns
verifies: [C6]
---

Framework: GoogleTest.

**Given** a sketch on the top of a box whose height is the parameter `tall`.

**When** `tall` is set to 0, so that there is no body, and then to 16.

**Then** the sketch is `face lost` at its last height after the first change, and lies at z = 16 without the status after the second.
