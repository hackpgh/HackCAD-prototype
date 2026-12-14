---
id: TC-3
title: Three ways to colour a body
verifies: [C5, C6]
---

Qt Test.

**Given** slots 1 Silver PLA, 2 White PLA, 3 Black PLA, 4 Natural PETG and three bodies in slot 1,
**when** the test drags White onto the first, picks Black in the second's right-click menu, and presses 4 with the third selected,
**then** the bodies have slots 2, 3 and 4, a pixel at the centre of each has its slot's colour within the shading tolerance of the capture, and three undos restore slot 1.
