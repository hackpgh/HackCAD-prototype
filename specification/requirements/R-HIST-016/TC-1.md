---
id: TC-1
title: Result and At this step
verifies: [C1, C2]
---

Qt Test.

**Given** a block: Sketch 1 of 90 × 60, Extrude 1 of 70 mm, and a pocket of 30 × 20 by 5 mm cut into its bottom by Sketch 2 and Extrude 2 (in place of Fillet and Shell, which are not built yet).

**When** Sketch 1 is opened, At this step is chosen, then the sketch is closed and opened again; then Sketch 2 is opened with At this step; then a sketch nothing is built on is opened.

**Then** at first the finished block is visible; At this step shows no body, while the model keeps Extrude 1; the second opening shows Result; Sketch 2 at this step shows the block without the pocket; the sketch nothing is built on has no switch; the rollback position never changes.
