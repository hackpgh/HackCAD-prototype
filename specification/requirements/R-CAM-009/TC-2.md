---
id: TC-2
title: The outline stays last
verifies: [C3]
---

**Runner.** GoogleTest (core)

**Given** a job with pin holes, a pocket and an outline.

**When** the outline is moved above the pocket, and the pocket above the pin holes.

**Then** both moves are refused with the reason, and the order is unchanged.
