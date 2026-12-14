---
id: TC-3
title: Shading follows the outline
verifies: [C1, C4]
---

Framework: Qt Test.

**Given** three sides of a square drawn with the Line tool.

**When** the fourth side is drawn to the first point; then it is turned into construction.

**Then** the region's shaded item appears when the side is finished, and is gone after the second step.
