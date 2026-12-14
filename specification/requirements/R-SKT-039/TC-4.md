---
id: TC-4
title: Parameters and projected lines
verifies: [C8]
---

Framework: GoogleTest.

**Given** a source with a dimension =hole_d and a projected edge.

**When** it is copied.

**Then** the copy's dimension still reads hole_d, and the projected edge is an ordinary locked line.
