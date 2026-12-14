---
id: TC-2
title: IDs survive solving and a round trip
verifies: [C1]
---

Framework: GoogleTest.

**Given** a sketch with one point, line, arc, circle and ellipse, with their IDs noted.

**When** it is solved, serialised, read back and solved again.

**Then** the five entities have the same types and IDs as at the start.
