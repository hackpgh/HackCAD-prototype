---
id: TC-4
title: Before and after a job exists
verifies: [C7, C8]
---

**Runner.** Qt Test (shell)

**Given** a project without a job, with the CAM tab open.

**When** Simulate is focused, and then the router table job is created.

**Then** Simulate is unavailable with "create a job first", and then the line reads "Shapeoko 3 XL · 21 × 15 in · fits" and Add setup is available.
