---
id: TC-2
title: Pointing without locking
verifies: [C3, C4, C5]
---

Qt Test, shell.

**Given** the built-in phone stand at step 2, with the properties panel collapsed and the Drawing tab open.
**When** the step is shown; then the member deletes the sketch.
**Then** the Model tab opens, the Extrude button has the ring, all other tools are enabled, and after the deletion "Undo to the last step" is offered and restores the sketch.
