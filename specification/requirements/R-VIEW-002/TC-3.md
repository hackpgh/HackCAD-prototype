---
id: TC-3
title: Projection and fit
verifies: [C6, C8]
---

Qt Test, shell.

**Given** the box in perspective.
**When** O is pressed twice; then one of two bodies is selected and "Zoom to fit" is run; then nothing is selected and it is run again.
**Then** the edge through the orbit point keeps its length on screen within 2 %; the selected body fills 70 to 95 % of the viewport's smaller side; and then both bodies do.
