---
id: TC-3
title: Sketching it
verifies: [C3, C6]
---

Qt Test.

**Given** the turning sketch,
**when** the test draws a line, types Ø1 1/2 for it, then Ø2 1/2, then moves a point across the centre line,
**then** the line is 3/4 in from the centre line with a ghost on the other side; the next two states show "The blank is 2 1/4 in" and "Stay on one side of the centre line", with Revolve leg disabled.

Automated: shell test `viewport_turning_test.sizesAndFaultsWhileDrawing`.
