---
id: TC-3
title: One size per group
verifies: [C7, C8]
---

Framework: Qt Test.

**Given** groups A (r_corner = 12) and B (30).

**When** the panel and the viewport are read.

**Then** A is blue and B green, each with its letter; there is one "r_corner = R12" and one "= A" tag, one "R30" and one "= B" tag.
