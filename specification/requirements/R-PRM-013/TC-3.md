---
id: TC-3
title: Edit while off
verifies: [C6, C7]
---

Framework: Qt Test.

**Given** the greyed pattern, and a fillet suppressed by hand.

**When** the pattern's panel is opened and its spacing changed; the fillet is hovered.

**Then** the panel shows "Off at the moment" and keeps the new spacing; the fillet's hover text is "Suppressed".
