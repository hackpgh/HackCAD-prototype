---
id: TC-5
title: Twice, and in a circle
verifies: [C7, C8]
---

Framework: GoogleTest.

**Given** a sketch with one projected edge, and a solid extruded from this sketch.

**When** the same edge is projected again; then an edge of the extruded solid is projected.

**Then** the entity count stays the same; the second is refused with "This edge is built from this sketch".
