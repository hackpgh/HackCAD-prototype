---
id: TC-3
title: Write safely and update
verifies: [C3, C6]
---

GoogleTest.

**Given** a project with version 1 of a space part, and a second process that reads the folder in a loop.

**When** version 2 is written 100 times in a row.

**Then** the reader never sees a broken file; the project still has version 1 and lists an available update; after accepting it has version 2 in one undo step.
