---
id: TC-4
title: Wrong picks
verifies: [C8, C9, C10]
---

**Runner.** Qt Test (shell)

**Given** the Joint panel with Slider chosen.

**When** two points are picked on spheres.

**Then** the panel asks for a straight edge or a flat face, no joint is added, and the first inserted part is still in place.
