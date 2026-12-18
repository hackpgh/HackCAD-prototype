---
id: TC-2
title: Common tools first in every type
verifies: [C3, C5]
---

Framework: Qt Test.

**Given** a window 1600 px wide, and a new project of each of the four types with nothing selected and "Show all tools" off.

**When** the Model toolbar is read; then a flat face of a box is selected; then "Show all tools" is turned on.

**Then** each toolbar begins Sketch, Extrude, Revolve, Sweep, Loft, Fillet and chamfer, Hole, Pattern, Combine, Measure, followed by that type's own tools, none twice, none in "More ▾"; with the face selected only the tools that can use a face show, the common ones first; with all tools shown the All crafts group begins with the ten common tools in that order.
