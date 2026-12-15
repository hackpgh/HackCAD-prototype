---
id: TC-5
title: Another face is never taken
verifies: [C7]
---

Framework: GoogleTest.

**Given** a plate with a boss, and a sketch on the top of the boss.

**When** the boss is deleted, and the project is saved and opened.

**Then** the sketch is `face lost` at the height of the boss, although the top of the plate faces the same way below it.
