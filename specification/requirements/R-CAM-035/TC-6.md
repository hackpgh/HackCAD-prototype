---
id: TC-6
title: White over copper
verifies: [C12]
---

**Runner.** GoogleTest (core)

**Given** a copper plane with a white circle, a white line, a white rectangle or a white disc larger than the pad over it; a white drill mark; white that lies beside or under copper; white as `White`, `#FFFfff`, `#ffffffff`, `rgba(255,255,255,1)` and `rgb(255 255 255)`; and copper in two colours, or in one colour with two spellings.

**When** it is imported.

**Then** the first four are refused with their place, and so is white in each spelling; the others are read with all their copper, and only the one with two colours names them.
