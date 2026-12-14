---
id: TC-2
title: A sketch keeps its plane
verifies: [C2]
---

GoogleTest.

**Given** a block with a step on top of it; a sketch on the top face of that step with a 10 mm circle, cut 5 mm deep.

**When** the upper step is deleted.

**Then** the sketch still has its circle and its old plane at the old height, and is in state check; the cut step is evaluated and not reported as a lost reference.
