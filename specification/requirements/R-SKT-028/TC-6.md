---
id: TC-6
title: Names, formulas and units in the field
verifies: [C9]
---

Framework: Qt Test; `ViewportDimensionTest::theUnitIsLeftOut`, `anAngleWithAName`, `aDoubleClickAndADrag` and `aWrongValueKeepsTheField`.

**Given** an open sketch with a placed size, a parameter `face_angle` and a parameter `depth`.

**When** a size is typed as "2 1/2", "=depth" and "=face_angle"; the label of a placed size is double-clicked; and a wrong text is typed.

**Then** each valid text is accepted with the value that it gives (a fraction without a unit in the unit of the project); the double-click opens the field on the label; the wrong text keeps the field open and the size unchanged.
