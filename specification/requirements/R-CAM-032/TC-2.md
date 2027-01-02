---
id: TC-2
title: A poor mesh
verifies: [C4, C5, C6]
---

**Runner.** GoogleTest (core)

**Given** a half-sphere mesh with one triangle missing and ten flipped, and a mushroom shape.

**When** maps are made.

**Then** the first gives a map that differs only at the gap; the second reports the hidden part under the cap as a share of the surface, without the one it stands on.
