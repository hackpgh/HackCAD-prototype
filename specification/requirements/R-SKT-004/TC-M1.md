---
id: TC-M1
title: Dragging feels immediate on the floor hardware
verifies: [C1]
---

Manual check at HackPGH.

**Given** the oldest supported HackPGH lab computer with the `sketch-200` project open.

**When** a member drags a corner of the outline around for 10 seconds.

**Then** the outline stays under the cursor with no visible lag, and the frame counter stays at or above 60 fps.
