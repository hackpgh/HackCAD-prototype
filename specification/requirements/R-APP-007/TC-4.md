---
id: TC-4
title: The member can see it
verifies: [C5]
---

Qt Test, shell, with a simulated clock at 14:32.

**Given** a project with unsaved changes.
**When** an autosave succeeds, and then the folder is made read-only and the next one fails.
**Then** the status bar first shows "recovery copy 14:32" and then an exclamation mark with a text starting "Can't autosave:".

On Windows a folder cannot be made read-only, so there another folder stands where the copy should go.
