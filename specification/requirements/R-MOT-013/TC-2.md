---
id: TC-2
title: Both sides follow
verifies: [C2]
---

**Runner.** GoogleTest (core)

**Given** the result of TC-1.

**When** rocker_l is changed to 15, and then undo is run twice.

**Then** both sides change, and then the copy is gone in one step.
