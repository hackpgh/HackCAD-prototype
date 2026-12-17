---
id: TC-4
title: What a body hides is dashed
verifies: [C5]
---

Framework: Qt Test.

**Given** Sketch 3 of TC-1 on the Top plane, which passes through the box, selected, seen from the front.

**When** the view is drawn.

**Then** the parts of the rectangle and the curves inside the box are dashed at 50 % opacity, and the parts outside it are solid.
