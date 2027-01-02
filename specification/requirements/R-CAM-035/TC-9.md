---
id: TC-9
title: Copper of closed lines alone
verifies: [C16]
---

**Runner.** GoogleTest (core) and Qt Test (shell)

**Given** copper files with nothing but closed lines of 0.15 mm, as SVG paths, as single lines that meet and as a DXF polyline, on the top and on the bottom; the same lines with an open line, with a filled pad, with a width of 1 mm and of 0.05 mm; and rings of pads around holes.

**When** each is imported, without a choice and as traces or edges.

**Then** closed lines of 0.15 mm make no job until one is chosen, and the finding names their width and a place; as traces the lines are copper and the inside is free, as edges the inside is copper up to the middle of the line; lines of 1 mm are traces with a note; the others are read as before and ask nothing.
