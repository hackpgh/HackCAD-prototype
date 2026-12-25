---
id: TC-6
title: The source is deleted
verifies: [C11]
---

Framework: GoogleTest.

**Given** a sketch that shows another one as a reference.

**When** the sketch is written and read again, the source sketch is deleted, and that is undone.

**Then** what is read is what was written; after the deletion the reference is marked as lost and its geometry is where it was; after the undo it is no longer lost.
