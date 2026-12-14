---
id: TC-5
title: Too large
verifies: [C7]
---

Framework: Qt Test.

**Given** a 40 × 20 rectangle with plain corners.

**When** a fillet of 25 is typed on one corner.

**Then** the field shows "Largest that fits: 20", and the corner is unchanged.
