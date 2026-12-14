---
id: TC-1
title: A motor's boss and holes
verifies: [C1, C2]
---

Framework: GoogleTest.

**Given** a motor body with a Ø22 boss and four Ø3 holes on a 31 mm square around its axis, and a sketch on its top face.

**When** the boss edge and the four hole edges are projected.

**Then** the sketch has five circles: Ø22 at (0,0), and four of Ø3 at (±15.5, ±15.5), within 1e-6 mm.
