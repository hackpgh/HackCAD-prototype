---
id: TC-5
title: A selected sketch is no body
verifies: [C2]
---

Qt Test, shell.

**Given** a project with a 40 × 40 × 10 mm extrude and a sketch, outside sketch mode.
**When** the sketch alone is selected; then the extrude's body is added; then the sketch with the top face.
**Then** the summary is blank and hidden; then it reads "1 body"; then "1 face · 1,600 mm²".

Test: `status_bar_test` `aSketchIsNoBody`.
