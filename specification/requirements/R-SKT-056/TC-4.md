---
id: TC-4
title: Rebuild, save, open and undo
verifies: [C2]
---

Framework: Qt Test.

**Given** a sketch on the top face of a box with a local origin at (12, 8) in its axes.

**When** the box is made 10 mm longer, the project is saved, closed and opened, and an undo and a redo are made.

**Then** the origin is at (12, 8) in the sketch's axes in each case and follows the face with the shapes.
