---
id: TC-4
title: No tapping support
verifies: [C5, C6]
---

**Runner.** GoogleTest (core)

**Given** the M5 holes on the shipped Shapeoko profile.

**When** operations are made.

**Then** spot and drill are made, and the tap step is refused with "tap these by hand" in its note. The setup sheet (R-CAM-028) takes the note over when it is built.
