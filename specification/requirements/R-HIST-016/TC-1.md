---
id: TC-1
title: Result and At this step
verifies: [C1, C2]
---

Qt Test.

**Given** the toaster body: footprint sketch 90 × 60, Extrude 1, Fillet 2, Shell 1.

**When** the sketch is opened, At this step is chosen, then the sketch is closed and opened again.

**Then** at first the rounded hollow body is visible; At this step shows no body; the second opening shows Result; the rollback position never changes.
