---
id: TC-2
title: Into the body and out
verifies: [C2, C5]
---

Qt Test.

**Given** the same region.

**When** the arrow is dragged to +10, −5 and +3 mm; then Cut is chosen by hand and the arrow dragged to +3 again.

**Then** the operation is Join, Cut, Join, Cut; at −5 the ghost is the removed 40 × 40 × 5 mm piece and the value has a cut icon.
