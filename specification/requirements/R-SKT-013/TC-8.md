---
id: TC-8
title: One drag, one step
verifies: [C10]
---

Framework: Qt Test, `viewport_edit_test aDragTrimsManyPieces`.

**Given** a line crossed by several others.

**When** the mouse drags across several pieces with T held, and then one undo is made.

**Then** the pieces are gone after the drag, and all are back after the undo.
