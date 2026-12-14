---
id: TC-2
title: The line follows the model
verifies: [C4, C5, C6]
---

Qt Test.

**Given** a baseplate of `plate_x` × `plate_y` cells of 42 mm, with plate_x = 3 and plate_y = 2 and the MK4,
**when** plate_x becomes 7,
**then** the line changes from "fits the Prusa MK4 (250 × 210)" to a red message with "44 mm" and the two actions, the body is outlined in red, and setting 3 again clears both.
