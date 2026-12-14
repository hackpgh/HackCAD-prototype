---
id: TC-3
title: GPL and static LGPL are refused
verifies: [C4, C5]
---

**Given** three fixtures: a library recorded as `GPL-3.0`, one recorded as `Proprietary`, and `opencascade` recorded as LGPL with the static triplet `arm64-osx`.
**When** the check runs on each.
**Then** all three fail: the first names the GPL licence, the second says the licence is not on the allowed list, the third says the library must be shared.
