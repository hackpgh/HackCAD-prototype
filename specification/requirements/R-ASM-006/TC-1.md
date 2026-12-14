---
id: TC-1
title: A motor on a bracket
verifies: [C1, C2, C3, C5]
---

**Runner.** GoogleTest (core)

**Given** a NEMA 17 in Footprint mode and a bracket with a 22 mm bore but no screw holes.

**When** it is dropped 5 px from the bore, and the second suggestion is taken.

**Then** the suggestions are the flange on the face with the shaft in the bore, at 0, 90, 180 and 270 degrees; on acceptance four holes on a 31 mm square are cut, and one undo removes the joint and the holes.
