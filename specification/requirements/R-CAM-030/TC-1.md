---
id: TC-1
title: A harmless file
verifies: [C1]
---

**Runner.** GoogleTest (core)

**Given** a profile with 300 x 180 x 75 mm travel and 1000 mm/min.

**When** the test is written.

**Then** the interpreter finds the square, the circle and the Z movement, the lowest Z while drawing is 10 mm and no point is below zero, the highest feed is 500 mm/min, the first moves of Z, X and Y are 1 mm long at 10 mm/min with a wait of 5 s after each, the next ones 4 mm at 60 mm/min or less, the file stops before every longer move and nothing moves by itself after a stop, and there is no M3, M4 or bit change.
