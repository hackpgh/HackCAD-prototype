---
id: TC-3
title: Parts that touch
verifies: [C6, C7]
---

**Runner.** GoogleTest (core)

**Given** a pod standing on a cabinet without joints, and a pod 5 mm above it.

**When** the assembly is opened.

**Then** the first gets one fixed joint marked as automatic, the second none; adding a slider between them removes the automatic one.
