---
id: TC-2
title: Edits can be undone
verifies: [C3]
---

**Runner.** GoogleTest (core)

**Given** the job from TC-1.

**When** an operation's depth is changed from 9.525 to 6 mm, an operation is moved, and setup B is deleted, then undo is run three times.

**Then** the job equals the original.
