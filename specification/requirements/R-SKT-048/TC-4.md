---
id: TC-4
title: Project shows the bodies
verifies: [C6]
---

Framework: Qt Test.

**Given** Sketch 2 of TC-2 open with the bodies hidden.

**When** Project is started, an edge of the body is clicked, and Esc ends the tool; then From part is started and Esc ends it.

**Then** the bodies show while Project is on and the edge can be picked; after Esc they are left out again and the button is still off; From part shows them in the same way.
