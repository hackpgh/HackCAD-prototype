---
id: TC-6
title: Undo takes back a whole shape
verifies: [C11]
---

Framework: GoogleTest.

**Given** a sketch in which a rectangle was just drawn with a typed width.

**When** undo runs once.

**Then** the sketch is empty.
