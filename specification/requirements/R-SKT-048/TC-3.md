---
id: TC-3
title: The model follows while hidden
verifies: [C5]
---

Framework: Qt Test.

**Given** Sketch 1 of TC-1, which an extrude of 20 mm uses, open with the bodies hidden.

**When** the rectangle's 60 mm dimension is changed to 80 mm, the rebuild ends, and the button is clicked.

**Then** the body shown is 100 × 80 × 20 mm, with no rebuild started by the click.
