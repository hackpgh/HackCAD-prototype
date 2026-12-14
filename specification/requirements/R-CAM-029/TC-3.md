---
id: TC-3
title: Unlikely values
verifies: [C5, C6]
---

**Runner.** GoogleTest (core)

**Given** a new profile.

**When** travel X of 0, 5, 9999 and -300 mm and a feed of 0 are entered, and then 11.8 with inches chosen.

**Then** the first five are refused with the range, and the last is stored as 299.72 mm and shown in both units.
