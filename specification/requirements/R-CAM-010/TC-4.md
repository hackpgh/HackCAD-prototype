---
id: TC-4
title: Too narrow
verifies: [C7, C8]
---

**Runner.** GoogleTest (core)

**Given** a pocket with a neck 5 mm wide, and a slot 5 mm wide, with a 6.35 mm bit.

**When** paths are made.

**Then** the first reports the neck's place and 5 mm; the second reports "no safe path" and produces no moves.
