---
id: TC-4
title: The attachment is a reference
verifies: [C2]
---

Framework: GoogleTest.

**Given** a sketch attached to a box's top face.

**When** the document is saved and its `document.json` is read.

**Then** the sketch's attachment holds the feature ID and generator path of the face, and no plane coordinates.
