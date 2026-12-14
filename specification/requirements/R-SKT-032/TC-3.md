---
id: TC-3
title: Radius, diameter and angle
verifies: [C5, C6]
---

Framework: GoogleTest.

**Given** a rounded corner R12, a Ø22 hole and a 105° corner.

**When** the layout is computed.

**Then** the radius has a centre mark, two dashed lines that end at the two tangent points, and a label outside the outline; the diameter's leader passes through the centre; the angle's label box lies in the corner and crosses neither line.
