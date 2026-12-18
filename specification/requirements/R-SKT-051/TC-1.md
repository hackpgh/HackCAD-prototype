---
id: TC-1
title: Sketch starts with a body selected
verifies: [C1]
---

Framework: Qt Test.

**Given** a Woodworking project with a 20 × 10 × 3/4 in board on the Top plane, and the board's body selected; then an edge of it selected; then nothing.

**When** Sketch is chosen in each case.

**Then** the Sketch tool is enabled in each case, the selection is empty once it starts, and the hint bar asks for a face or plane; with one flat face selected instead, the sketch starts on that face as before.
