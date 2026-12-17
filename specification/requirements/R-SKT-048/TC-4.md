---
id: TC-4
title: Project shows the bodies
verifies: [C6]
---

Framework: Qt Test.

**Given** Sketch 1 of TC-1 open with the bodies hidden.

**When** Project is started, an edge of the body is clicked, and Esc ends the tool.

**Then** the bodies show while Project is on and the edge can be picked; after Esc they are left out again and the button is still off.
