---
id: TC-3
title: Radius, diameter and angle
verifies: [C5, C6]
---

Framework: Qt Test.

**Given** a quarter arc R20, a Ø30 circle and a 60° corner.

**When** the layout is computed.

**Then** the radius has a centre mark, two dashed lines from the centre that end at the two ends of the arc, and a label outside the outline; the diameter's leader passes through the centre; the angle's label box lies in the corner and crosses neither line.
