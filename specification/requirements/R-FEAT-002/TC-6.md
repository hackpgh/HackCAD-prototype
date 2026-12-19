---
id: TC-6
title: Extrude starts on a selected sketch
verifies: [C10]
---

Framework: Qt Test (sketch_tools_test aSelectedSketchCanBeMadeAPart).

**Given** a new project of each type whose only step is a sketch on the Top plane: a 100 × 60 mm rectangle with four circles inside it, which makes five closed regions.

**When** the sketch is selected and Extrude is chosen.

**Then** Extrude is on with that sketch and one region picked: the rectangle with its four holes, not the discs inside them.
