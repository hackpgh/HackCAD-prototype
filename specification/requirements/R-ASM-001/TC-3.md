---
id: TC-3
title: Delete and undo
verifies: [C6, C7]
---

**Runner.** GoogleTest (core)

**Given** an instance with two joints.

**When** it is deleted, and then undo is run.

**Then** the joints go with it, and the instance and both joints come back.
