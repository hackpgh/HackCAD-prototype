---
id: TC-4
title: What is gone is not selected
verifies: [C8]
---

Qt Test, shell.

**Given** a project with one block and a face of it selected.
**When** the height of the block changes; then its part is deleted; then, with the face selected again, another project with a block of the same ID is opened.
**Then** the face is still selected after the change, and nothing is selected after the deletion or the opening.
