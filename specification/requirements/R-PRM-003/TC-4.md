---
id: TC-4
title: A value that breaks a feature
verifies: [C7]
---

Framework: GoogleTest.

**Given** a shell with the thickness wall on a box 10 high.

**When** wall becomes 8.

**Then** wall is 8, the shell has an error, and the features before it are built.
