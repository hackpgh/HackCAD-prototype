---
id: TC-2
title: Applied at once
verifies: [C1, C3, C5]
---

Qt Test, shell.

**Given** a 3D print project with Motion on and one feature made with a Motion tool.
**When** the type is changed to Machining from the chip, and Motion is turned off in Project ▸ Tool sets.
**Then** the shelves are those of machining; the switcher and the Motion tools are gone; the project was not reopened; and double-clicking the feature opens its settings.
