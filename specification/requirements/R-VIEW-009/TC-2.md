---
id: TC-2
title: Glow through a window
verifies: [C3, C4]
---

Qt Test, shell (SRC-24#p19, step 18).

**Given** a 1.2 mm translucent PETG window in an opaque wall, with a glowing body 5 mm behind it.
**When** the glow is off and then on.
**Then** the window's mean brightness rises by at least 30 %, the opaque wall's front changes by less than 2 %, and a body behind the window can be made out through it.
