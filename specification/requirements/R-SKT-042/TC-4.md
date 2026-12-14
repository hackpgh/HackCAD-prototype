---
id: TC-4
title: A computer without the font
verifies: [C4, C5]
---

Framework: GoogleTest.

**Given** a project saved with a text in a test font that is then removed.

**When** the project is opened, rebuilt and saved.

**Then** the outlines are bit-identical, and the words and the font's name are kept.
