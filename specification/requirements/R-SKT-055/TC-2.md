---
id: TC-2
title: Spacing at every zoom
verifies: [C2, C3]
---

Framework: Qt Test.

**Given** a sketch in inch fractions, zoomed in steps from 5 % to 400 %.

**When** the labelled lines and the boxes of the labels are read at each zoom, then the zoom is moved in and out by 1 % steps across each point where n changes.

**Then** the labelled lines are at least 48 px apart (96 px at 200 % scale), at least 12 px wider than the widest label, the boxes of two labels never touch and none lies in the corner, the line through the origin is labelled at every zoom, and n does not change back until the lines are 56 px apart.
