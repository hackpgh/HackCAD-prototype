---
id: TC-3
title: Smooth while dragging
verifies: [C3]
---

Benchmark in CI (trend), and manual on the lab PC before 1.0 (limit).

**Given** a model of 500,000 triangles.
**When** the plane is dragged from end to end in 5 s.
**Then** the mean rate is 30 fps or more on the lab PC, and at most 10 % below the stored value in CI.
